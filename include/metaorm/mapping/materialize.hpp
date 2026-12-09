#pragma once

#include <metaorm/entity/metadata.hpp>
#include <metaorm/entity/optional.hpp>

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace metaorm::detail {

/**
 * Parses a single text-encoded database cell into C++ type T.
 */
template<typename T>
T fromField(const std::string_view text, const bool isNull) {
    using Type = std::remove_cvref_t<T>;

    if constexpr (isOptional<Type>) {
        using Value = Type::value_type;
        static_assert(!isOptional<Value>, "Nested optional types are not supported");
        static_assert(!std::is_reference_v<Value>, "Optional references are not supported");

        if (isNull) {
            return std::nullopt;
        }
        return Type{fromField<Value>(text, false)};
    } else {
        if (isNull) {
            throw std::runtime_error{"Unexpected NULL value for non-optional field"};
        }

        if constexpr (std::is_same_v<Type, bool>) {
            if (text == "t" || text == "true" || text == "1") {
                return true;
            }
            if (text == "f" || text == "false" || text == "0") {
                return false;
            }
            throw std::runtime_error{"Invalid boolean field value: " + std::string{text}};
        } else if constexpr (
            std::is_integral_v<Type> &&
            std::is_signed_v<Type> &&
            !std::is_same_v<Type, char> &&
            !std::is_same_v<Type, wchar_t>
        ) {
            static_assert(
                std::numeric_limits<Type>::digits <=
                    std::numeric_limits<std::int64_t>::digits,
                "Integer exceeds the supported field range"
            );

            Type value{};
            const char* begin{text.data()};
            const char* end{begin + text.size()};
            const auto [ptr, ec]{std::from_chars(begin, end, value)};
            if (ec != std::errc{} || ptr != end) {
                throw std::runtime_error{"Invalid integer field value: " + std::string{text}};
            }
            return value;
        } else if constexpr (std::is_same_v<Type, float> || std::is_same_v<Type, double>) {
            Type value{};
            const char* begin{text.data()};
            const char* end{begin + text.size()};
            const auto [ptr, ec]{std::from_chars(begin, end, value)};
            if (ec != std::errc{} || ptr != end) {
                throw std::runtime_error{
                    "Invalid floating-point field value: " + std::string{text}};
            }
            return value;
        } else if constexpr (std::is_same_v<Type, std::string>) {
            return std::string{text};
        } else {
            static_assert(false, "Unsupported C++ field type for result materialization");
        }
    }
}

template<typename Table>
consteval auto columnNamesFor() {
    constexpr auto metadata{metaorm::detail::metadataFor<Table>};
    std::array<std::string_view, metadata.columns.size()> names{};
    for (std::size_t i{}; i < metadata.columns.size(); ++i) {
        names[i] = metadata.columns[i].name;
    }
    return names;
}

template<std::size_t N, typename ResultLike>
std::array<int, N> resolveColumnIndices(
    const std::array<std::string_view, N>& columnNames, const ResultLike& res) {
    std::array<int, N> indices{};
    indices.fill(-1);

    const int resultColumns{res.columns()};
    for (int col{}; col < resultColumns; ++col) {
        const std::string_view name{res.columnName(col)};
        for (std::size_t i{}; i < N; ++i) {
            if (columnNames[i] == name && indices[i] == -1) {
                indices[i] = col;
                break;
            }
        }
    }

    for (std::size_t i{}; i < N; ++i) {
        if (indices[i] == -1) {
            throw std::runtime_error{
                "Missing column in query result: " + std::string{columnNames[i]}};
        }
    }

    return indices;
}

/**
 * Materializes all rows from a Result-compatible object into a vector of Table entities.
 */
template<typename Table, typename ResultLike>
std::vector<std::remove_cvref_t<Table>> materialize(const ResultLike& res) {
    using Type = std::remove_cvref_t<Table>;
    static_assert(std::is_class_v<Type>, "Entity materialization requires a class or struct");
    static_assert(
        std::is_default_constructible_v<Type>,
        "Entity type must be default constructible"
    );

    constexpr auto metadata{metaorm::detail::metadataFor<Type>};
    constexpr auto columnNames{columnNamesFor<Type>()};
    constexpr std::size_t columnCount{metadata.columns.size()};

    const auto columnIndices{resolveColumnIndices(columnNames, res)};
    const int rowCount{res.rows()};

    std::vector<Type> entities{};
    entities.reserve(static_cast<std::size_t>(rowCount));

    for (int row{}; row < rowCount; ++row) {
        Type entity{};
        template for (constexpr auto columnIndex :
                      std::views::iota(std::size_t{}, columnCount)) {
            constexpr auto column{metadata.columns[columnIndex]};
            using Field = [:column.type:];
            static_assert(!std::is_reference_v<Field>, "Reference entity fields are not supported");
            static_assert(!std::is_const_v<Field>, "Cannot materialize into const entity fields");

            const int col{columnIndices[columnIndex]};
            const bool nullCell{res.isNull(row, col)};
            const std::string_view cell{nullCell ? std::string_view{} : res.value(row, col)};
            entity.[:column.member:] = fromField<Field>(cell, nullCell);
        }
        entities.push_back(std::move(entity));
    }

    return entities;
}

} // namespace metaorm::detail
