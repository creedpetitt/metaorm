#include <gtest/gtest.h>

#include <metaorm/entity/annotation.hpp>
#include <metaorm/sql/update.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace {

using namespace metaorm;

struct [[= table{"users"}]] User {
    [[= primary, = generated]]
    std::int64_t id{};

    std::string username{};
    std::optional<std::int32_t> age{};

    [[= column{"is_active"}]]
    bool isActive{true};

    [[= ignore]]
    std::string ignoredNote{};
};

struct [[= table{"items"}]] CompositeItem {
    [[= primary]]
    std::int32_t tenantId{};

    [[= primary]]
    std::int32_t itemId{};

    std::string label{};
};

TEST(UpdateTests, GeneratesExpectedSqlAndParametersForSinglePrimaryKey) {
    const User user{
        .id = 5,
        .username = "alice_v2",
        .age = std::nullopt,
        .isActive = false,
        .ignoredNote = "skip"
    };

    const auto pgCmd{sql::update<Dialect::Postgres>(user)};
    constexpr auto expectedPgSql{
        "UPDATE \"users\" SET \"username\" = $1, \"age\" = $2, \"is_active\" = $3 "
        "WHERE \"id\" = $4;"};
    static_assert(sql::detail::updateSqlFor<Dialect::Postgres, User> == expectedPgSql);
    EXPECT_EQ(pgCmd.sql, expectedPgSql);

    const auto sqliteCmd{sql::update<Dialect::Sqlite>(user)};
    constexpr auto expectedSqliteSql{
        "UPDATE \"users\" SET \"username\" = ?, \"age\" = ?, \"is_active\" = ? "
        "WHERE \"id\" = ?;"};
    static_assert(sql::detail::updateSqlFor<Dialect::Sqlite, User> == expectedSqliteSql);
    EXPECT_EQ(sqliteCmd.sql, expectedSqliteSql);

    const auto mysqlCmd{sql::update<Dialect::MySql>(user)};
    constexpr auto expectedMysqlSql{
        "UPDATE `users` SET `username` = ?, `age` = ?, `is_active` = ? "
        "WHERE `id` = ?;"};
    static_assert(sql::detail::updateSqlFor<Dialect::MySql, User> == expectedMysqlSql);
    EXPECT_EQ(mysqlCmd.sql, expectedMysqlSql);

    ASSERT_EQ(pgCmd.parameters.size(), 4U);
    EXPECT_EQ(std::get<std::string>(pgCmd.parameters[0]), "alice_v2");
    EXPECT_TRUE(std::holds_alternative<std::monostate>(pgCmd.parameters[1]));
    EXPECT_EQ(std::get<bool>(pgCmd.parameters[2]), false);
    EXPECT_EQ(std::get<std::int64_t>(pgCmd.parameters[3]), 5);
}

TEST(UpdateTests, SupportsCompositePrimaryKey) {
    const CompositeItem item{.tenantId = 10, .itemId = 20, .label = "widget"};
    const auto cmd{sql::update<Dialect::Postgres>(item)};

    constexpr auto expectedSql{
        "UPDATE \"items\" SET \"label\" = $1 WHERE \"tenantId\" = $2 AND \"itemId\" = $3;"};
    static_assert(sql::detail::updateSqlFor<Dialect::Postgres, CompositeItem> == expectedSql);
    EXPECT_EQ(cmd.sql, expectedSql);

    ASSERT_EQ(cmd.parameters.size(), 3U);
    EXPECT_EQ(std::get<std::string>(cmd.parameters[0]), "widget");
    EXPECT_EQ(std::get<std::int64_t>(cmd.parameters[1]), 10);
    EXPECT_EQ(std::get<std::int64_t>(cmd.parameters[2]), 20);
}

} // namespace
