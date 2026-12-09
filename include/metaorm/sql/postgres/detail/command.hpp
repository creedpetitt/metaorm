#pragma once

#include <cstddef>
#include <meta>
#include <metaorm/mapping/parameter.hpp>
#include <metaorm/sql/postgres/detail/common.hpp>
#include <metaorm/sql/postgres/detail/validate.hpp>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <vector>

namespace metaorm::sql::postgres {

struct Command {
    std::string_view sql;
    std::vector<Parameter> parameters;
};

namespace detail {

template<typename Table, typename... Pks>
std::vector<Parameter> packPkParameters(const Pks&... pks) {
    using Type = std::remove_cvref_t<Table>;
    constexpr auto metadata{validatedMetadata<Type>()};
    constexpr std::size_t pkCount{countPrimaryKeys(metadata)};
    static_assert(pkCount > 0, "PostgreSQL entity requires at least one primary key column");
    static_assert(sizeof...(Pks) == pkCount, "Argument count must match primary key column count");

    return {metaorm::detail::toParameter(pks)...};
}

template<typename Table>
void appendPkParameters(const Table& entity, std::vector<Parameter>& parameters) {
    using Type = std::remove_cvref_t<Table>;
    constexpr auto metadata{metaorm::detail::metadataFor<Type>};
    template for (constexpr auto columnIndex :
                  std::views::iota(std::size_t{}, metadata.columns.size())) {
        constexpr auto column{metadata.columns[columnIndex]};
        if constexpr (column.isPK) {
            parameters.push_back(metaorm::detail::toParameter(entity.[:column.member:]));
        }
    }
}

} // namespace detail

} // namespace metaorm::sql::postgres
