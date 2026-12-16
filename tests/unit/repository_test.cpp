#include <gtest/gtest.h>

#include <metaorm.hpp>

#include <cstdint>
#include <string>
#include <type_traits>

namespace {

struct User {
    [[= metaorm::primary, = metaorm::generated]]
    std::int64_t id{};

    std::string username{};
};

TEST(RepositoryTests, BorrowsMutableDatabaseAndNormalizesEntityType) {
    using Repo = metaorm::Repository<const User&>;
    
    static_assert(std::is_same_v<Repo::EntityType, User>);
    static_assert(std::is_constructible_v<Repo, metaorm::Database&>);
    static_assert(!std::is_constructible_v<Repo, const metaorm::Database&>);

    SUCCEED();
}

} // namespace
