#pragma once

#include <cstddef>
#include <meta>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/sql/postgres/detail/common.hpp>
#include <metaorm/sql/postgres/detail/types.hpp>
#include <metaorm/sql/postgres/detail/validate.hpp>
#include <ranges>
#include <string>
#include <string_view>

namespace metaorm::sql::postgres {

struct CreateTableOptions {
    bool ifNotExists{false};
};

namespace detail {

// Appends the opening line: name users -> CREATE TABLE "users" ( followed by a newline
constexpr void appendTableHeader(std::string& sql, const std::string_view name,
                                 const CreateTableOptions options) {
    sql += "CREATE TABLE ";
    if (options.ifNotExists) {
        sql += "IF NOT EXISTS ";
    }
    appendIdentifier(sql, name);
    sql += " (\n";
}

consteval void appendColumn(std::string& sql, const ColumnMetadata& column, const pSqlType type,
                            const bool needsSeparator) {
    if (needsSeparator) {
        sql += ",\n";
    }
    sql += "    ";
    appendIdentifier(sql, column.name);
    sql += ' ';
    if (column.maxLength.has_value()) {
        sql += "VARCHAR(";
        appendDecimal(sql, *column.maxLength);
        sql += ')';
    } else {
        sql += sqlTypeName(type);
    }
    if (column.isGenerated) {
        sql += " GENERATED ALWAYS AS IDENTITY";
    } else if (!column.isNullable) {
        sql += " NOT NULL";
    }
}

template<std::size_t N>
consteval void appendPrimaryKey(std::string& sql, const EntityMetadata<N>& metadata) {
    bool first{true};
    for (const auto& column : metadata.columns) {
        if (!column.isPK) {
            continue;
        }
        if (first) {
            sql += ",\n    PRIMARY KEY (";
            first = false;
        } else {
            sql += ", ";
        }
        appendIdentifier(sql, column.name);
    }
    if (!first) {
        sql += ')';
    }
}

} // namespace detail

template<typename Table>
consteval std::string_view createTable(CreateTableOptions options = {}) {
    constexpr auto metadata{detail::validatedMetadata<Table>()};

    std::string sql{};
    detail::appendTableHeader(sql, metadata.tableName, options);

    template for (constexpr auto columnIndex :
                  std::views::iota(std::size_t{}, metadata.columns.size())) {
        constexpr auto column{metadata.columns[columnIndex]};
        using Field = [:column.type:];
        detail::appendColumn(sql, column, detail::getSqlType<Field>(), columnIndex > 0);
    }

    detail::appendPrimaryKey(sql, metadata);
    sql += "\n);";

    // The returned view refers to promoted static characters, not this local string.
    return std::define_static_string(sql);
}

} // namespace metaorm::sql::postgres
