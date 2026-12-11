#pragma once

#include <cstddef>
#include <metaorm/driver/dialect.hpp>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/sql/command.hpp>
#include <metaorm/sql/detail/common.hpp>
#include <metaorm/sql/detail/validate.hpp>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql {

namespace detail {

template<Dialect D, std::size_t N>
constexpr void appendSelectColumns(std::string& sql, const EntityMetadata<N>& metadata) {
    for (std::size_t i{}; i < N; ++i) {
        if (i > 0) {
            sql += ", ";
        }
        appendIdentifier<D>(sql, metadata.columns[i].name);
    }
}

template<Dialect D, typename Table>
consteval std::string selectFrom() {
    constexpr auto metadata{validatedMetadata<Table>()};

    std::string sql{"SELECT "};
    appendSelectColumns<D>(sql, metadata);
    sql += " FROM ";
    appendIdentifier<D>(sql, metadata.tableName);
    return sql;
}

template<Dialect D, typename Table>
consteval std::string_view selectAllSql() {
    std::string sql{selectFrom<D, Table>()};
    sql += ';';
    return std::define_static_string(sql);
}

template<Dialect D, typename Table>
consteval std::string_view findByPkSql() {
    constexpr auto metadata{validatedMetadata<Table>()};
    std::string sql{selectFrom<D, Table>()};
    appendWherePk<D>(sql, metadata, 1);
    sql += ';';
    return std::define_static_string(sql);
}

template<Dialect D, typename Table>
inline constexpr std::string_view selectAllSqlFor{
    selectAllSql<D, std::remove_cvref_t<Table>>()};

template<Dialect D, typename Table>
inline constexpr std::string_view findByPkSqlFor{
    findByPkSql<D, std::remove_cvref_t<Table>>()};

} // namespace detail

template<Dialect D, typename Table>
consteval std::string_view selectAll() {
    return detail::selectAllSqlFor<D, Table>;
}

template<Dialect D, typename Table, typename... Pks>
Command findByPk(const Pks&... pks) {
    return Command{
        .sql = detail::findByPkSqlFor<D, Table>,
        .parameters = detail::packPkParameters<Table>(pks...)
    };
}

} // namespace metaorm::sql
