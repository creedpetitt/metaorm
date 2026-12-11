#pragma once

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

template<Dialect D, typename Table>
consteval std::string_view removeSql() {
    constexpr auto metadata{validatedMetadata<Table>()};

    std::string sql{"DELETE FROM "};
    appendIdentifier<D>(sql, metadata.tableName);
    appendWherePk<D>(sql, metadata, 1);
    sql += ';';
    return std::define_static_string(sql);
}

template<Dialect D, typename Table>
inline constexpr std::string_view removeSqlFor{
    removeSql<D, std::remove_cvref_t<Table>>()};

} // namespace detail

template<Dialect D, typename Table>
Command remove(const Table& entity) {
    using Type = std::remove_cvref_t<Table>;

    Command cmd{
        .sql = detail::removeSqlFor<D, Type>,
        .parameters = {}
    };

    detail::appendPkParameters(entity, cmd.parameters);
    return cmd;
}

template<Dialect D, typename Table, typename... Pks>
Command removeByPk(const Pks&... pks) {
    return Command{
        .sql = detail::removeSqlFor<D, Table>,
        .parameters = detail::packPkParameters<Table>(pks...)
    };
}

} // namespace metaorm::sql
