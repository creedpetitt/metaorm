#include <gtest/gtest.h>

#include <metaorm/entity/annotation.hpp>
#include <metaorm/sql/insert.hpp>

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
    std::string ignoredNote{"skip"};
};

struct GeneratedOnly {
    [[= primary, = generated]]
    std::int64_t id{};
};

TEST(InsertTests, GeneratesSqlAndParametersSkippingGeneratedAndIgnored) {
    const User user{
        .id = 99,
        .username = "alice",
        .age = 30,
        .isActive = true,
        .ignoredNote = "should_not_bind"
    };

    const auto pgCmd{sql::insert<Dialect::Postgres>(user)};
    constexpr auto expectedPgSql{
        "INSERT INTO \"users\" (\"username\", \"age\", \"is_active\") VALUES ($1, $2, $3);"};
    static_assert(sql::detail::insertSqlFor<Dialect::Postgres, User> == expectedPgSql);
    EXPECT_EQ(pgCmd.sql, expectedPgSql);

    const auto sqliteCmd{sql::insert<Dialect::Sqlite>(user)};
    constexpr auto expectedSqliteSql{
        "INSERT INTO \"users\" (\"username\", \"age\", \"is_active\") VALUES (?, ?, ?);"};
    static_assert(sql::detail::insertSqlFor<Dialect::Sqlite, User> == expectedSqliteSql);
    EXPECT_EQ(sqliteCmd.sql, expectedSqliteSql);

    const auto mysqlCmd{sql::insert<Dialect::MySql>(user)};
    constexpr auto expectedMySqlInsert{
        "INSERT INTO `users` (`username`, `age`, `is_active`) VALUES (?, ?, ?);"};
    static_assert(sql::detail::insertSqlFor<Dialect::MySql, User> == expectedMySqlInsert);
    EXPECT_EQ(mysqlCmd.sql, expectedMySqlInsert);

    ASSERT_EQ(pgCmd.parameters.size(), 3U);
    EXPECT_EQ(std::get<std::string>(pgCmd.parameters[0]), "alice");
    EXPECT_EQ(std::get<std::int64_t>(pgCmd.parameters[1]), 30);
    EXPECT_EQ(std::get<bool>(pgCmd.parameters[2]), true);
}

TEST(InsertTests, BindsNulloptAsMonostate) {
    const User user{
        .id = 0,
        .username = "bob",
        .age = std::nullopt,
        .isActive = false
    };

    const auto cmd{sql::insert<Dialect::Postgres>(user)};
    ASSERT_EQ(cmd.parameters.size(), 3U);
    EXPECT_EQ(std::get<std::string>(cmd.parameters[0]), "bob");
    EXPECT_TRUE(std::holds_alternative<std::monostate>(cmd.parameters[1]));
    EXPECT_EQ(std::get<bool>(cmd.parameters[2]), false);
}

TEST(InsertTests, GeneratesDefaultValuesWhenAllMappedColumnsAreGenerated) {
    const GeneratedOnly row{.id = 7};
    const auto cmd{sql::insert<Dialect::Postgres>(row)};

    constexpr auto expectedSql{"INSERT INTO \"GeneratedOnly\" DEFAULT VALUES;"};
    static_assert(sql::detail::insertSqlFor<Dialect::Postgres, GeneratedOnly> == expectedSql);
    EXPECT_EQ(cmd.sql, expectedSql);
    EXPECT_TRUE(cmd.parameters.empty());

    const auto mysqlCmd{sql::insert<Dialect::MySql>(row)};
    constexpr auto expectedMySql{"INSERT INTO `GeneratedOnly` () VALUES ();"};
    static_assert(sql::detail::insertSqlFor<Dialect::MySql, GeneratedOnly> == expectedMySql);
    EXPECT_EQ(mysqlCmd.sql, expectedMySql);
    EXPECT_TRUE(mysqlCmd.parameters.empty());
}

} // namespace
