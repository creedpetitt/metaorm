#pragma once

#include <cstddef>
#include <meta>
#include <metaorm/driver/dialect.hpp>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/mapping/parameter.hpp>
#include <metaorm/sql/command.hpp>
#include <metaorm/sql/detail/common.hpp>
#include <metaorm/sql/detail/validate.hpp>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql {

namespace detail {

template<Dialect D>
constexpr void appendToInsertInto(std::string& sql, const std::string_view tableName) {
    sql += "INSERT INTO ";
    appendIdentifier<D>(sql, tableName);
}

template<Dialect D>
constexpr void appendValues(std::string& sql, const std::size_t parameterCount) {
    sql += " VALUES (";
    for (std::size_t i{}; i < parameterCount; ++i) {
        if (i > 0) {
            sql += ", ";
        }
        appendPlaceholder<D>(sql, i + 1);
    }
    sql += ')';
}

template<Dialect D, typename Table>
consteval std::string_view insertSql() {
    constexpr auto metadata{validatedMetadata<Table>()};

    std::string sql{};
    appendToInsertInto<D>(sql, metadata.tableName);

    std::size_t paramCount{};
    for (const auto& column : metadata.columns) {
        if (column.isGenerated) {
            continue;
        }
        if (paramCount == 0) {
            sql += " (";
        } else {
            sql += ", ";
        }
        appendIdentifier<D>(sql, column.name);
        ++paramCount;
    }

    if (paramCount == 0) {
        if constexpr (D == Dialect::MySql) {
            sql += " () VALUES ()";
        } else {
            sql += " DEFAULT VALUES";
        }
    } else {
        sql += ')';
        appendValues<D>(sql, paramCount);
    }
    sql += ';';

    return std::define_static_string(sql);
}

template<Dialect D, typename Table>
inline constexpr std::string_view insertSqlFor{
    insertSql<D, std::remove_cvref_t<Table>>()};

} // namespace detail

template<Dialect D, typename Table>
Command insert(const Table& entity) {
    using Type = std::remove_cvref_t<Table>;

    Command cmd{
        .sql = detail::insertSqlFor<D, Type>,
        .parameters = {}
    };

    constexpr auto metadata{metaorm::detail::metadataFor<Type>};
    template for (constexpr auto columnIndex :
                  std::views::iota(std::size_t{}, metadata.columns.size())) {
        constexpr auto column{metadata.columns[columnIndex]};
        if constexpr (!column.isGenerated) {
            cmd.parameters.push_back(
                metaorm::detail::toParameter(entity.[:column.member:])
            );
        }
    }
    return cmd;
}

} // namespace metaorm::sql
