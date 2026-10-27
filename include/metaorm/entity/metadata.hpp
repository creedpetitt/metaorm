#pragma once 

#include "reflection.hpp"
#include "annotation.hpp"

#include <metaorm/detail/optional.hpp>

#include <array>
#include <meta>
#include <cstddef>
#include <optional>
#include <string_view>
#include <type_traits>

/*
 * This class holds and builds metadata for each entity.
 */

namespace metaorm {

struct ColumnMetadata {
    std::string_view name{};
    std::meta::info member{};
    std::meta::info type{};
    std::optional<std::size_t> maxLength{};

    bool isPK{false};
    bool isNullable{false};
    bool isGenerated{false};
    bool isIgnored{false};
};

template<std::size_t N>
struct EntityMetadata {
    std::string_view tableName{};
    std::array<ColumnMetadata, N> columns{};
};

consteval bool isNullableMember(std::meta::info member) {
    auto optionalProperty{
        std::meta::substitute(
            ^^metaorm::detail::isOptional,
            {std::meta::type_of(member)}
        )
    };

    const bool optional{
        std::meta::extract<bool>(optionalProperty)
    };

    if (hasAnnotation<null>(member) && !optional) {
        throw "A nullable member must use std::optional";
    }

    return optional;
}

consteval std::string_view columnName(std::meta::info member) {
    auto annotations{std::meta::annotations_of_with_type(member, ^^column)};
    if (annotations.empty()) {
        return std::meta::identifier_of(member);
    }
    if (annotations.size() > 1) {
        throw "A member must not have multiple column name annotations";
    }
    return std::meta::extract<column>(annotations[0]).name;
}

consteval std::string_view tableName(std::meta::info entity) {
    entity = std::meta::dealias(entity);
    auto annotations{std::meta::annotations_of_with_type(entity, ^^table)};
    if (annotations.empty()) {
        return std::meta::identifier_of(entity);
    }

    if (annotations.size() > 1) {
        throw "An entity must not have multiple table name annotations";
    }
    return std::meta::extract<table>(annotations[0]).name;
}

consteval std::optional<std::size_t> columnMaxLength(std::meta::info member) {
    auto annotations{std::meta::annotations_of_with_type(member, ^^maxLength)};
    if (annotations.empty()) {
        return std::nullopt;
    }
    if (annotations.size() > 1) {
        throw "A member must not have multiple maximum length annotations";
    }
    return std::meta::extract<maxLength>(annotations[0]).value;
}

consteval ColumnMetadata makeColumnMetadata(std::meta::info member) {
    return ColumnMetadata{
        .name = columnName(member),
        .member = member,
        .type = std::meta::type_of(member),
        .maxLength = columnMaxLength(member),
        .isPK = hasAnnotation<primaryKey>(member),
        .isNullable = isNullableMember(member),
        .isGenerated = hasAnnotation<generatedTag>(member), 
        .isIgnored = hasAnnotation<ignored>(member),
    };
}

template<typename T>
consteval std::size_t mappedColumnCount() {
    std::size_t count{};
    for (auto member : members<T>()) {
        if (!hasAnnotation<ignored>(member)) {
            ++count;
        }
    }
    return count;
}

template<typename T>
consteval auto createMetadata() {
    using Type = std::remove_cvref_t<T>;
    constexpr std::size_t N{mappedColumnCount<Type>()};
    auto fields{members<Type>()};

    std::array<ColumnMetadata, N> columns{};
    if constexpr (N > 0) {
        std::size_t index{};
        for (auto member : fields) {
            if (hasAnnotation<ignored>(member)) {
                continue;
            }
            columns[index++] = makeColumnMetadata(member);
        }
    }

    return EntityMetadata<N>{
        .tableName = tableName(^^Type),
        .columns = columns
    };
}

} //namespace metaorm