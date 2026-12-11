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

template<Dialect D, typename Table>
consteval std::string_view updateSql() {
    constexpr auto metadata{validatedMetadata<Table>()};

    std::string sql{"UPDATE "};
    appendIdentifier<D>(sql, metadata.tableName);
    sql += " SET ";

    std::size_t setCount{};
    for (const auto& column : metadata.columns) {
        if (column.isPK || column.isGenerated) {
            continue;
        }
        if (setCount > 0) {
            sql += ", ";
        }
        appendIdentifier<D>(sql, column.name);
        sql += " = ";
        appendPlaceholder<D>(sql, ++setCount);
    }

    if (setCount == 0) {
        throw "UPDATE requires at least one non-primary, non-generated column";
    }

    appendWherePk<D>(sql, metadata, setCount + 1);
    sql += ';';
    return std::define_static_string(sql);
}

template<Dialect D, typename Table>
inline constexpr std::string_view updateSqlFor{
    updateSql<D, std::remove_cvref_t<Table>>()};

} // namespace detail

template<Dialect D, typename Table>
Command update(const Table& entity) {
    using Type = std::remove_cvref_t<Table>;

    Command cmd{
        .sql = detail::updateSqlFor<D, Type>,
        .parameters = {}
    };

    constexpr auto metadata{metaorm::detail::metadataFor<Type>};
    template for (constexpr auto columnIndex :
                  std::views::iota(std::size_t{}, metadata.columns.size())) {
        constexpr auto column{metadata.columns[columnIndex]};
        if constexpr (!column.isPK && !column.isGenerated) {
            cmd.parameters.push_back(metaorm::detail::toParameter(entity.[:column.member:]));
        }
    }

    detail::appendPkParameters(entity, cmd.parameters);
    return cmd;
}

} // namespace metaorm::sql
