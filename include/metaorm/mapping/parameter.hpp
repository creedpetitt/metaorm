#pragma once

#include <metaorm/entity/optional.hpp>

#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>
#include <variant>

namespace metaorm {

using Parameter = std::variant<
    std::monostate,
    std::int64_t,
    double,
    std::string,
    bool
>;

namespace detail {

template<typename T>
Parameter toParameter(const T& value) {
    using Type = std::remove_cvref_t<T>;

    if constexpr (isOptional<Type>) {
        using Value = Type::value_type;

        static_assert(
            !isOptional<Value>,
            "Nested optional types are not supported"
        );

        if (!value.has_value()) {
            return std::monostate{};
        }

        return toParameter(*value);
    } else if constexpr (std::is_same_v<Type, bool>) {
        return value;
    } else if constexpr (
        std::is_integral_v<Type> &&
        std::is_signed_v<Type> &&
        !std::is_same_v<Type, char> &&
        !std::is_same_v<Type, wchar_t>
    ) {
        static_assert(
            std::numeric_limits<Type>::digits <=
                std::numeric_limits<std::int64_t>::digits,
            "Integer exceeds the supported parameter range"
        );

        return static_cast<std::int64_t>(value);
    } else if constexpr (
        std::is_same_v<Type, float> ||
        std::is_same_v<Type, double>
    ) {
        return static_cast<double>(value);
    } else if constexpr (std::is_same_v<Type, std::string>) {
        return value;
    } else {
        static_assert(false, "Unsupported C++ parameter type");
    }
}

} // namespace detail
} // namespace metaorm