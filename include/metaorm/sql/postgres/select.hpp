#pragma once

#include <cstddef>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/sql/postgres/detail/command.hpp>
#include <metaorm/sql/postgres/detail/common.hpp>
#include <metaorm/sql/postgres/detail/validate.hpp>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql::postgres {

namespace detail {

template<std::size_t N>
constexpr void appendSelectColumns(std::string& sql, const EntityMetadata<N>& metadata) {
    for (std::size_t i{}; i < N; ++i) {
        if (i > 0) {
            sql += ", ";
        }
        appendIdentifier(sql, metadata.columns[i].name);
    }
}

template<typename Table>
consteval std::string selectFrom() {
    constexpr auto metadata{validatedMetadata<Table>()};

    std::string sql{"SELECT "};
    appendSelectColumns(sql, metadata);
    sql += " FROM ";
    appendIdentifier(sql, metadata.tableName);
    return sql;
}

template<typename Table>
consteval std::string_view selectAllSql() {
    std::string sql{selectFrom<Table>()};
    sql += ';';
    return std::define_static_string(sql);
}

template<typename Table>
consteval std::string_view findByPkSql() {
    constexpr auto metadata{validatedMetadata<Table>()};
    std::string sql{selectFrom<Table>()};
    appendWherePk(sql, metadata, 1);
    sql += ';';
    return std::define_static_string(sql);
}

template<typename Table>
inline constexpr std::string_view selectAllSqlFor{
    selectAllSql<std::remove_cvref_t<Table>>()};

template<typename Table>
inline constexpr std::string_view findByPkSqlFor{
    findByPkSql<std::remove_cvref_t<Table>>()};

} // namespace detail

template<typename Table>
consteval std::string_view selectAll() {
    return detail::selectAllSqlFor<Table>;
}

template<typename Table, typename... Pks>
Command findByPk(const Pks&... pks) {
    return Command{
        .sql = detail::findByPkSqlFor<Table>,
        .parameters = detail::packPkParameters<Table>(pks...)
    };
}

} // namespace metaorm::sql::postgres
