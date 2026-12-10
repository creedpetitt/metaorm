#pragma once

#include <cstddef>
#include <meta>
#include <metaorm/entity/metadata.hpp>
#include <ranges>
#include <type_traits>

namespace metaorm::sql::detail {

template<typename Field>
consteval void validateBaseColumn(const ColumnMetadata& column) {
    static_assert(!std::is_reference_v<Field>, "Reference entity fields are not supported");
    if (column.isPK && column.isNullable) {
        throw "Primary key columns must not be nullable";
    }
    if (column.isGenerated && column.isNullable) {
        throw "Identity columns must not be nullable";
    }
}

template<typename T>
consteval void validateEntity() {
    if (!std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty()) {
        throw "Entity inheritance is not supported";
    }
}

/**
 * Validates common entity/column invariants across SQL dialects and returns metadata.
 */
template<typename Table>
consteval auto validatedMetadata() {
    using Type = std::remove_cvref_t<Table>;

    if constexpr (!std::is_class_v<Type>) {
        static_assert(std::is_class_v<Type>, "Entity must be a class or struct");
        return metaorm::EntityMetadata<0>{};
    } else {
        validateEntity<Type>();
        constexpr auto metadata{metaorm::detail::metadataFor<Type>};
        if (metadata.columns.empty()) {
            throw "Entity requires at least one mapped column";
        }

        template for (constexpr auto columnIndex :
                      std::views::iota(std::size_t{}, metadata.columns.size())) {
            constexpr auto column{metadata.columns[columnIndex]};
            using Field = [:column.type:];
            validateBaseColumn<Field>(column);
        }

        return metadata;
    }
}

} // namespace metaorm::sql::detail
