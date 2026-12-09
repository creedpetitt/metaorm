#pragma once

#include <metaorm/sql/postgres/detail/command.hpp>
#include <metaorm/sql/postgres/detail/common.hpp>
#include <metaorm/sql/postgres/detail/validate.hpp>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql::postgres {

namespace detail {

template<typename Table>
consteval std::string_view removeSql() {
    constexpr auto metadata{validatedMetadata<Table>()};

    std::string sql{"DELETE FROM "};
    appendIdentifier(sql, metadata.tableName);
    appendWherePk(sql, metadata, 1);
    sql += ';';
    return std::define_static_string(sql);
}

template<typename Table>
inline constexpr std::string_view removeSqlFor{
    removeSql<std::remove_cvref_t<Table>>()};

} // namespace detail

template<typename Table>
Command remove(const Table& entity) {
    using Type = std::remove_cvref_t<Table>;

    Command cmd{
        .sql = detail::removeSqlFor<Type>,
        .parameters = {}
    };

    detail::appendPkParameters(entity, cmd.parameters);
    return cmd;
}

template<typename Table, typename... Pks>
Command removeByPk(const Pks&... pks) {
    return Command{
        .sql = detail::removeSqlFor<Table>,
        .parameters = detail::packPkParameters<Table>(pks...)
    };
}

} // namespace metaorm::sql::postgres
