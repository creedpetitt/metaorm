#pragma once

#include <array>
#include <meta>
#include <string_view>
#include <type_traits>
#include <vector>

namespace metaorm {

/*
 * Returns a vector containing metadata for each memeber in type T
 */
template <typename T>
consteval std::vector<std::meta::info> members() {
    return std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unprivileged());
}

/*
 * Execute function Func for each public member in T.
 */
template <typename T, typename Func>
constexpr void forEachMember(Func&& func) {
    using Type = std::remove_cvref_t<T>;

    static constexpr auto fields = std::define_static_array(members<Type>());

    template for (constexpr auto field : fields) {
        func(field);
    }
}

/*
 * Execute function Func for each public field in T.
 */
template <typename T, typename Func>
constexpr void forEachField(T&& obj, Func&& func) {
    using Type = std::remove_cvref_t<T>;

    static constexpr auto fields = std::define_static_array(members<Type>());

    template for (constexpr auto field :fields) {
        func(std::meta::identifier_of(field), obj.[:field:]);
    }
}

}  // namespace metaorm
