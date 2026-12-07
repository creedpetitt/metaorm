#pragma once

#include <cstddef>
#include <limits>
#include <meta>
#include <metaorm/entity/metadata.hpp>
#include <metaorm/sql/postgres/detail/types.hpp>
#include <ranges>
#include <type_traits>

namespace metaorm::sql::postgres::detail {

template<typename Field>
consteval void validateColumn(const ColumnMetadata& column) {
    static_assert(!std::is_reference_v<Field>, "Reference entity fields are not supported");
    constexpr auto type{getSqlType<Field>()};
    if (column.isPK && column.isNullable) {
        throw "Primary key columns must not be nullable";
    }
    if (column.maxLength.has_value()) {
        if (type != pSqlType::Text) {
            throw "Maximum length is only supported for string columns";
        }
        if (column.maxLength == 0 || column.maxLength > 10'485'760) {
            throw "PostgreSQL VARCHAR length must be between 1 and 10485760";
        }
    }
    if (column.isGenerated) {
        if (column.isNullable) {
            throw "Identity columns must not be nullable";
        }
        if (type != pSqlType::SmallInt && type != pSqlType::Integer && type != pSqlType::BigInt) {
            throw "Identity columns require a supported signed integer type";
        }
        constexpr auto digits{std::numeric_limits<std::remove_cvref_t<Field>>::digits};
        if (digits != 15 && digits != 31 && digits != 63) {
            throw "Identity columns require a matching 16, 32, or 64-bit signed integer range";
        }
    }
}

template<typename T>
consteval void validateEntity() {
    if (!std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty()) {
        throw "Entity inheritance is not supported";
    }
}

/**
 * Validates that Table is a supported non-empty PostgreSQL entity and returns its metadata.
 */
template<typename Table>
consteval auto validatedMetadata() {
    using Type = std::remove_cvref_t<Table>;

    if constexpr (!std::is_class_v<Type>) {
        static_assert(std::is_class_v<Type>, "PostgreSQL entity must be a class or struct");
        return metaorm::EntityMetadata<0>{};
    } else {
        validateEntity<Type>();
        constexpr auto metadata{metaorm::detail::metadataFor<Type>};
        if (metadata.columns.empty()) {
            throw "PostgreSQL entity requires at least one mapped column";
        }

        template for (constexpr auto columnIndex :
                      std::views::iota(std::size_t{}, metadata.columns.size())) {
            constexpr auto column{metadata.columns[columnIndex]};
            using Field = [:column.type:];
            validateColumn<Field>(column);
        }

        return metadata;
    }
}

} // namespace metaorm::sql::postgres::detail
