#pragma once 

#include <meta>
#include <cstddef>
#include <string_view>

/*
 * This class holds annotations for each entity.
 */

namespace metaorm {

struct primaryKey{};
struct generatedTag{};
struct null{};
struct ignored{};

inline constexpr primaryKey primary{};
inline constexpr generatedTag generated{};
inline constexpr null nullable{};
inline constexpr ignored ignore{};

struct maxLength {
    std::size_t value{};

    consteval explicit maxLength(const std::size_t limit) : value{limit} {
        if (limit == 0) {
            throw "A maximum length must be positive";
        }
    }
};

struct column {
    const char* name{};

    consteval explicit column(std::string_view value)
        : name{std::define_static_string(value)} {
        if (value.empty()) {
            throw "A column name must not be empty";
        }
        if (value.find('\0') != std::string_view::npos) {
            throw "A column name must not contain a null character";
        }
    }
};

struct table {
    const char* name{};

    consteval explicit table(std::string_view value)
        : name{std::define_static_string(value)} {
        if (value.empty()) {
            throw "A table name must not be empty";
        }

        if (value.find('\0') != std::string_view::npos) {
            throw "A table name must not contain a null character";
        }
    }
};

template<typename Annotation>
consteval bool hasAnnotation(const std::meta::info member) {
    return !std::meta::annotations_of_with_type(
        member,
        ^^Annotation
    ).empty();
}

} // namespace metaorm 
