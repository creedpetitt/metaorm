#pragma once

#include <limits>
#include <metaorm/entity/optional.hpp>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql::sqlite::detail {

enum class SqliteType {
    Integer,
    Real,
    Text,
    Null
};

template<typename T>
consteval SqliteType getSqlType() {
    using Type = std::remove_cvref_t<T>;

    if constexpr (metaorm::isOptional<Type>) {
        using Value = Type::value_type;
        static_assert(!metaorm::isOptional<Value>, "Nested optional types not supported");
        static_assert(!std::is_reference_v<Value>, "Optional references not supported");
        return getSqlType<Value>();
    } else if constexpr (std::is_same_v<Type, bool>) {
        return SqliteType::Integer;
    } else if constexpr (std::is_integral_v<Type> && std::is_signed_v<Type>
                         && !std::is_same_v<Type, char> && !std::is_same_v<Type, wchar_t>) {
        static_assert(
            std::numeric_limits<Type>::digits <= 63,
            "Signed integer exceeds the SQLite INTEGER range");
        return SqliteType::Integer;
    } else if constexpr (std::is_same_v<Type, float> || std::is_same_v<Type, double>) {
        return SqliteType::Real;
    } else if constexpr (std::is_same_v<Type, std::string>) {
        return SqliteType::Text;
    } else {
        static_assert(!sizeof(Type*), "Unsupported C++ type for SQLite mapping");
    }
    return SqliteType::Null;
}

constexpr std::string_view sqlTypeName(const SqliteType type) {
    switch (type) {
        case SqliteType::Integer:
            return "INTEGER";
        case SqliteType::Real:
            return "REAL";
        case SqliteType::Text:
            return "TEXT";
        default:
            return "NULL";
    }
}

} // namespace metaorm::sql::sqlite::detail
