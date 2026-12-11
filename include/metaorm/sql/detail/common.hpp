#pragma once

#include <cstddef>
#include <meta>
#include <metaorm/driver/dialect.hpp>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/mapping/parameter.hpp>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace metaorm::sql {

struct CreateTableOptions {
    bool ifNotExists{false};
};

namespace detail {

/*
 Append a table or column name in dialect identifier quotes, e.g. "users" or `users`.
 If the name itself contains the quote character, write it twice.
*/
template<Dialect D>
constexpr void appendIdentifier(std::string& sql, const std::string_view name) {
    if (name.empty() || name.find('\0') != std::string_view::npos) {
        throw "SQL identifiers must be non-empty and contain no null characters";
    }
    constexpr char quote{D == Dialect::MySql ? '`' : '"'};
    sql += quote;
    for (const char character : name) {
        if (character == quote) {
            sql += quote;
        }
        sql += character;
    }
    sql += quote;
}

constexpr void appendDecimal(std::string& sql, const std::size_t value) {
    if (value >= 10) {
        appendDecimal(sql, value / 10);
    }
    sql += static_cast<char>('0' + value % 10);
}

template<Dialect D>
constexpr void appendPlaceholder(std::string& sql, const std::size_t index) {
    if constexpr (D == Dialect::Postgres) {
        sql += '$';
        appendDecimal(sql, index);
    } else {
        sql += '?';
    }
}

constexpr void appendPlaceholder(
    std::string& sql, const Dialect dialect, const std::size_t index) {
    if (dialect == Dialect::Postgres) {
        sql += '$';
        appendDecimal(sql, index);
    } else {
        sql += '?';
    }
}

template<std::size_t N>
consteval std::size_t countPrimaryKeys(const EntityMetadata<N>& metadata) {
    std::size_t count{};
    for (const auto& column : metadata.columns) {
        if (column.isPK) {
            ++count;
        }
    }
    return count;
}

template<Dialect D, std::size_t N>
constexpr void appendWherePk(
    std::string& sql, const EntityMetadata<N>& metadata, std::size_t paramIndex) {
    bool first{true};
    for (const auto& column : metadata.columns) {
        if (!column.isPK) {
            continue;
        }
        sql += first ? " WHERE " : " AND ";
        first = false;
        appendIdentifier<D>(sql, column.name);
        sql += " = ";
        appendPlaceholder<D>(sql, paramIndex++);
    }
    if (first) {
        throw "Entity requires at least one primary key column";
    }
}

template<typename Table, typename... Pks>
std::vector<Parameter> packPkParameters(const Pks&... pks) {
    using Type = std::remove_cvref_t<Table>;
    constexpr auto metadata{metaorm::detail::metadataFor<Type>};
    constexpr std::size_t pkCount{countPrimaryKeys(metadata)};
    static_assert(pkCount > 0, "Entity requires at least one primary key column");
    static_assert(sizeof...(Pks) == pkCount, "Argument count must match primary key column count");

    return {metaorm::detail::toParameter(pks)...};
}

template<typename Table>
void appendPkParameters(const Table& entity, std::vector<Parameter>& parameters) {
    using Type = std::remove_cvref_t<Table>;
    constexpr auto metadata{metaorm::detail::metadataFor<Type>};
    template for (constexpr auto columnIndex :
                  std::views::iota(std::size_t{}, metadata.columns.size())) {
        constexpr auto column{metadata.columns[columnIndex]};
        if constexpr (column.isPK) {
            parameters.push_back(metaorm::detail::toParameter(entity.[:column.member:]));
        }
    }
}

} // namespace detail

} // namespace metaorm::sql
