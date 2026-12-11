#pragma once

#include <limits>
#include <metaorm/entity/optional.hpp>
#include <string_view>
#include <type_traits>

namespace metaorm::sql::mysql::detail {

enum class MySqlType {
    TinyInt,
    SmallInt,
    Int,
    BigInt,
    Float,
    Double,
    Boolean,
    Text,
    Null
};

/**
 * Maps a supported C++ field type (unwrapping std::optional) to MySqlType.
 */
template<typename T>
consteval MySqlType getSqlType() {
    using Type = std::remove_cvref_t<T>;

    if constexpr (metaorm::isOptional<Type>) {
        using Value = Type::value_type;
        static_assert(!metaorm::isOptional<Value>, "Nested optional types not supported");
        static_assert(!std::is_reference_v<Value>, "Optional references not supported");
        return getSqlType<Value>();
    } else if constexpr (std::is_same_v<Type, bool>) {
        return MySqlType::Boolean;
    } else if constexpr (std::is_integral_v<Type> && std::is_signed_v<Type>
                         && !std::is_same_v<Type, char> && !std::is_same_v<Type, wchar_t>) {
        constexpr auto digits{std::numeric_limits<Type>::digits};
        if constexpr (digits <= 7) {
            return MySqlType::TinyInt;
        } else if constexpr (digits <= 15) {
            return MySqlType::SmallInt;
        } else if constexpr (digits <= 31) {
            return MySqlType::Int;
        } else if constexpr (digits <= 63) {
            return MySqlType::BigInt;
        } else {
            static_assert(digits <= 63, "Signed integer exceeds the MySQL BIGINT range");
        }
    } else if constexpr (std::is_same_v<Type, float>) {
        return MySqlType::Float;
    } else if constexpr (std::is_same_v<Type, double>) {
        return MySqlType::Double;
    } else if constexpr (std::is_same_v<Type, std::string>) {
        return MySqlType::Text;
    } else {
        static_assert(!sizeof(Type*), "Unsupported C++ type for MySQL mapping");
    }
    return MySqlType::Null;
}

constexpr std::string_view sqlTypeName(const MySqlType type) {
    switch (type) {
        case MySqlType::TinyInt:
            return "TINYINT";
        case MySqlType::SmallInt:
            return "SMALLINT";
        case MySqlType::Int:
            return "INT";
        case MySqlType::BigInt:
            return "BIGINT";
        case MySqlType::Float:
            return "FLOAT";
        case MySqlType::Double:
            return "DOUBLE";
        case MySqlType::Boolean:
            return "BOOLEAN";
        case MySqlType::Text:
            return "TEXT";
        default:
            return "NULL";
    }
}

} // namespace metaorm::sql::mysql::detail
