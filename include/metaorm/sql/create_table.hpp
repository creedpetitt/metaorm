#pragma once

#include <cstddef>
#include <limits>
#include <meta>
#include <metaorm/driver/dialect.hpp>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/sql/detail/common.hpp>
#include <metaorm/sql/detail/validate.hpp>
#include <metaorm/sql/mysql/detail/types.hpp>
#include <metaorm/sql/postgres/detail/types.hpp>
#include <metaorm/sql/sqlite/detail/types.hpp>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql {

namespace detail {

template<Dialect D>
constexpr void validateDialectIdentifier(const std::string_view name) {
    if constexpr (D == Dialect::Postgres) {
        if (name.empty() || name.size() > 63 || name.find('\0') != std::string_view::npos) {
            throw "PostgreSQL identifiers must contain 1 to 63 bytes and no null characters";
        }
    } else if constexpr (D == Dialect::MySql) {
        if (name.empty() || name.size() > 64 || name.find('\0') != std::string_view::npos) {
            throw "MySQL identifiers must contain 1 to 64 bytes and no null characters";
        }
    }
}

template<Dialect D, typename Field>
consteval void validateDialectColumn(const ColumnMetadata& column, const std::size_t pkCount) {
    validateDialectIdentifier<D>(column.name);

    if constexpr (D == Dialect::Postgres) {
        constexpr auto type{postgres::detail::getSqlType<Field>()};

        if (column.maxLength.has_value()) {
            if (type != postgres::detail::pSqlType::Text) {
                throw "Maximum length is only supported for string columns";
            }
            if (column.maxLength == 0 || column.maxLength > 10'485'760) {
                throw "PostgreSQL VARCHAR length must be between 1 and 10485760";
            }
        }

        if (column.isGenerated) {
            using postgres::detail::pSqlType;
            if (type != pSqlType::SmallInt && type != pSqlType::Integer && type != pSqlType::BigInt) {
                throw "Identity columns require a supported signed integer type";
            }
            constexpr auto digits{std::numeric_limits<std::remove_cvref_t<Field>>::digits};
            if (digits != 15 && digits != 31 && digits != 63) {
                throw "Identity columns require a matching 16, 32, or 64-bit signed integer range";
            }
        }
    } else if constexpr (D == Dialect::MySql) {
        constexpr auto type{mysql::detail::getSqlType<Field>()};

        if (column.maxLength.has_value()) {
            if (type != mysql::detail::MySqlType::Text) {
                throw "Maximum length is only supported for string columns";
            }
            if (column.maxLength == 0 || column.maxLength > 65'535) {
                throw "MySQL VARCHAR length must be between 1 and 65535";
            }
        }

        if (column.isPK && type == mysql::detail::MySqlType::Text && !column.maxLength.has_value()) {
            throw "MySQL TEXT primary key columns require a maxLength";
        }

        if (column.isGenerated) {
            using mysql::detail::MySqlType;
            if (!column.isPK || pkCount != 1) {
                throw "MySQL AUTO_INCREMENT columns must be a single primary key";
            }
            if (type != MySqlType::TinyInt && type != MySqlType::SmallInt &&
                type != MySqlType::Int && type != MySqlType::BigInt) {
                throw "Identity columns require a supported signed integer type";
            }
        }
    } else {
        constexpr auto type{sqlite::detail::getSqlType<Field>()};

        if (column.maxLength.has_value()) {
            if (type != sqlite::detail::SqliteType::Text) {
                throw "Maximum length is only supported for string columns";
            }
            if (column.maxLength == 0) {
                throw "A maximum length must be positive";
            }
        }

        if (column.isGenerated) {
            if (!column.isPK || pkCount != 1) {
                throw "SQLite AUTOINCREMENT columns must be a single primary key";
            }
            using Base = std::remove_cvref_t<Field>;
            if (type != sqlite::detail::SqliteType::Integer || std::is_same_v<Base, bool>) {
                throw "Identity columns require a supported signed integer type";
            }
        }
    }
}

template<Dialect D>
constexpr void appendTableHeader(
    std::string& sql, const std::string_view name, const CreateTableOptions options) {
    sql += "CREATE TABLE ";
    if (options.ifNotExists) {
        sql += "IF NOT EXISTS ";
    }
    appendIdentifier<D>(sql, name);
    sql += " (\n";
}

template<Dialect D, typename Field>
consteval void appendDialectColumn(
    std::string& sql, const ColumnMetadata& column, const bool needsSeparator) {
    if (needsSeparator) {
        sql += ",\n";
    }
    sql += "    ";
    appendIdentifier<D>(sql, column.name);
    sql += ' ';

    if constexpr (D == Dialect::Postgres) {
        constexpr auto type{postgres::detail::getSqlType<Field>()};
        if (column.maxLength.has_value()) {
            sql += "VARCHAR(";
            appendDecimal(sql, *column.maxLength);
            sql += ')';
        } else {
            sql += postgres::detail::sqlTypeName(type);
        }
        if (column.isGenerated) {
            sql += " GENERATED ALWAYS AS IDENTITY";
        } else if (!column.isNullable) {
            sql += " NOT NULL";
        }
    } else if constexpr (D == Dialect::MySql) {
        constexpr auto type{mysql::detail::getSqlType<Field>()};
        if (column.maxLength.has_value()) {
            sql += "VARCHAR(";
            appendDecimal(sql, *column.maxLength);
            sql += ')';
        } else {
            sql += mysql::detail::sqlTypeName(type);
        }
        if (column.isGenerated) {
            sql += " NOT NULL AUTO_INCREMENT";
        } else if (!column.isNullable) {
            sql += " NOT NULL";
        }
    } else {
        constexpr auto type{sqlite::detail::getSqlType<Field>()};
        sql += sqlite::detail::sqlTypeName(type);
        if (column.isPK && column.isGenerated) {
            sql += " PRIMARY KEY AUTOINCREMENT";
        } else if (!column.isNullable) {
            sql += " NOT NULL";
        }
    }
}

template<Dialect D, std::size_t N>
consteval void appendPrimaryKey(std::string& sql, const EntityMetadata<N>& metadata) {
    bool first{true};
    for (const auto& column : metadata.columns) {
        if (!column.isPK) {
            continue;
        }
        if constexpr (D == Dialect::Sqlite) {
            if (column.isGenerated) {
                continue;
            }
        }
        if (first) {
            sql += ",\n    PRIMARY KEY (";
            first = false;
        } else {
            sql += ", ";
        }
        appendIdentifier<D>(sql, column.name);
    }
    if (!first) {
        sql += ')';
    }
}

} // namespace detail

/**
 * Generates a compile-time CREATE TABLE statement for Table in dialect D.
 */
template<Dialect D, typename Table>
consteval std::string_view createTable(CreateTableOptions options = {}) {
    constexpr auto metadata{detail::validatedMetadata<Table>()};
    detail::validateDialectIdentifier<D>(metadata.tableName);
    constexpr std::size_t pkCount{detail::countPrimaryKeys(metadata)};

    std::string sql{};
    detail::appendTableHeader<D>(sql, metadata.tableName, options);

    template for (constexpr auto columnIndex :
                  std::views::iota(std::size_t{}, metadata.columns.size())) {
        constexpr auto column{metadata.columns[columnIndex]};
        using Field = [:column.type:];
        detail::validateDialectColumn<D, Field>(column, pkCount);
        detail::appendDialectColumn<D, Field>(sql, column, columnIndex > 0);
    }

    detail::appendPrimaryKey<D>(sql, metadata);
    sql += "\n);";

    return std::define_static_string(sql);
}

} // namespace metaorm::sql
