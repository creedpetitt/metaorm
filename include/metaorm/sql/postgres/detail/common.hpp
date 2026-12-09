#pragma once

#include <cstddef>
#include <metaorm/entity/metadata.hpp>
#include <string>
#include <string_view>

namespace metaorm::sql::postgres::detail {

/*
 Append a table or column name in SQL double quotes, e.g. users becomes "users"
 If the name itself contains a double quote, write it twice.
*/
constexpr void appendIdentifier(std::string& sql, const std::string_view name) {
    // The error literal documents this logic.
    if (name.empty() || name.size() > 63 || name.find('\0') != std::string_view::npos) {
        throw "PostgreSQL identifiers must contain 1 to 63 bytes and no null characters";
    }
    sql += '"';
    for (const char character : name) {
        if (character == '"') {
            sql += '"';
        }
        sql += character;
    }
    sql += '"';
}

/*
 Appends decimal digits: sql "VARCHAR(" + value 255 -> sql "VARCHAR(255"
*/
constexpr void appendDecimal(std::string& sql, const std::size_t value) {
    if (value >= 10) {
        appendDecimal(sql, value / 10);
    }
    sql += static_cast<char>('0' + value % 10);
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

template<std::size_t N>
constexpr void appendWherePk(
    std::string& sql, const EntityMetadata<N>& metadata, std::size_t paramIndex) {
    bool first{true};
    for (const auto& column : metadata.columns) {
        if (!column.isPK) {
            continue;
        }
        sql += first ? " WHERE " : " AND ";
        first = false;
        appendIdentifier(sql, column.name);
        sql += " = $";
        appendDecimal(sql, paramIndex++);
    }
    if (first) {
        throw "PostgreSQL entity requires at least one primary key column";
    }
}

} // namespace metaorm::sql::postgres::detail
