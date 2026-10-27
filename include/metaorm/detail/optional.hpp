#pragma once

#include <optional>
#include <type_traits>

namespace metaorm::detail {

template<typename T>
inline constexpr bool optionalType{false};

template<typename U>
inline constexpr bool optionalType<std::optional<U>>{true};

template<typename T>
inline constexpr bool isOptional{optionalType<std::remove_cvref_t<T>>};

} // namespace metaorm::detail
