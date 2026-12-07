#pragma once

#include <string_view>
#include <string>

namespace metaorm::sql::postgres::detail {

/*
 Append a table or column name in SQL double quotes, e.g. users becomes "users"
 If the name itself contains a double quote, write it twice.
*/
constexpr void appendIdentifier(std::string& sql, const std::string_view name) {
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

}