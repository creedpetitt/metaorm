#include <gtest/gtest.h>

#include <metaorm/entity/annotation.hpp>
#include <metaorm/sql/remove.hpp>

#include <cstdint>
#include <string>
#include <variant>

namespace {

using namespace metaorm;

struct [[= table{"users"}]] User {
    [[= primary, = generated]]
    std::int64_t id{};

    std::string username{};
};

struct [[= table{"items"}]] CompositeItem {
    [[= primary]]
    std::int32_t tenantId{};

    [[= primary]]
    std::int32_t itemId{};

    std::string label{};
};

TEST(RemoveTests, GeneratesExpectedSqlAndParametersFromEntity) {
    const User user{.id = 12, .username = "alice"};
    const auto pgCmd{sql::remove<Dialect::Postgres>(user)};

    constexpr auto expectedPgSql{"DELETE FROM \"users\" WHERE \"id\" = $1;"};
    static_assert(sql::detail::removeSqlFor<Dialect::Postgres, User> == expectedPgSql);
    EXPECT_EQ(pgCmd.sql, expectedPgSql);

    const auto sqliteCmd{sql::remove<Dialect::Sqlite>(user)};
    constexpr auto expectedSqliteSql{"DELETE FROM \"users\" WHERE \"id\" = ?;"};
    static_assert(sql::detail::removeSqlFor<Dialect::Sqlite, User> == expectedSqliteSql);
    EXPECT_EQ(sqliteCmd.sql, expectedSqliteSql);

    const auto mysqlCmd{sql::remove<Dialect::MySql>(user)};
    constexpr auto expectedMysqlSql{"DELETE FROM `users` WHERE `id` = ?;"};
    static_assert(sql::detail::removeSqlFor<Dialect::MySql, User> == expectedMysqlSql);
    EXPECT_EQ(mysqlCmd.sql, expectedMysqlSql);

    ASSERT_EQ(pgCmd.parameters.size(), 1U);
    EXPECT_EQ(std::get<std::int64_t>(pgCmd.parameters[0]), 12);
}

TEST(RemoveTests, SupportsRemoveByCompositePrimaryKey) {
    const auto cmd{sql::removeByPk<Dialect::Postgres, CompositeItem>(3, 4)};

    constexpr auto expectedSql{
        "DELETE FROM \"items\" WHERE \"tenantId\" = $1 AND \"itemId\" = $2;"};
    static_assert(sql::detail::removeSqlFor<Dialect::Postgres, CompositeItem> == expectedSql);
    EXPECT_EQ(cmd.sql, expectedSql);

    ASSERT_EQ(cmd.parameters.size(), 2U);
    EXPECT_EQ(std::get<std::int64_t>(cmd.parameters[0]), 3);
    EXPECT_EQ(std::get<std::int64_t>(cmd.parameters[1]), 4);
}

} // namespace
