#pragma once

#include <metaorm/detail/optional.hpp>

#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

namespace metaorm::sql::postgres::detail {

enum class pSqlType {
    SmallInt,
    Integer,
    BigInt,
    DoublePrecision,
    Text,
    Boolean,
    Real,
    Null
};

// This function maps C++ types to PostgreSQL types.
template<typename T>
consteval pSqlType getSqlType() {
    using Type = std::remove_cvref_t<T>;

    if constexpr (metaorm::detail::isOptional<Type>) {
        using Value = Type::value_type;
        static_assert(!metaorm::detail::isOptional<Value>, "Nested optional types not supported");
        static_assert(!std::is_reference_v<Value>, "Optional references not supported");
        return getSqlType<Value>();
    } else if constexpr (std::is_same_v<Type, bool>) {
        return pSqlType::Boolean;
    } else if constexpr (std::is_integral_v<Type> && std::is_signed_v<Type>
                         && !std::is_same_v<Type, char> && !std::is_same_v<Type, wchar_t>) {
        constexpr auto digits{std::numeric_limits<Type>::digits};
        if constexpr (digits <= 15) {
            return pSqlType::SmallInt;
        } else if constexpr (digits <= 31) {
            return pSqlType::Integer;
        } else if constexpr (digits <= 63) {
            return pSqlType::BigInt;
        } else {
            static_assert(digits <= 63, "Signed integer exceeds the PostgreSQL BIGINT range");
        }
    } else if constexpr (std::is_same_v<Type, float>) {
        return pSqlType::Real;
    } else if constexpr (std::is_same_v<Type, double>) {
        return pSqlType::DoublePrecision;
    } else if constexpr (std::is_same_v<Type, std::string>) {
        return pSqlType::Text;
    } else {
        static_assert(!sizeof(Type*), "Unsupported C++ type for PostgreSQL mapping");
    }
    return pSqlType::Null;
}

constexpr std::string_view sqlTypeName(const pSqlType type) {
    switch (type) {
        case pSqlType::SmallInt:
            return "SMALLINT";
        case pSqlType::Integer:
            return "INTEGER";
        case pSqlType::BigInt:
            return "BIGINT";
        case pSqlType::DoublePrecision:
            return "DOUBLE PRECISION";
        case pSqlType::Text:
            return "TEXT";
        case pSqlType::Boolean:
            return "BOOLEAN";
        case pSqlType::Real:
            return "REAL";
        default:
            return "NULL";
    }
}

} // namespace metaorm::sql::postgres:detail
