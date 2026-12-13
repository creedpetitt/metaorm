#include <gtest/gtest.h>

#include <metaorm/entity/annotation.hpp>
#include <metaorm/sql/select.hpp>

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

struct [[= table{"quote\"table"}]] EscapedEntity {
    [[= column{"col\"one"}]]
    std::int32_t value{};
};

struct [[= table{"back`tick"}]] MySqlEscapedEntity {
    [[= column{"col`one"}]]
    std::int32_t value{};
};

struct [[= table{"items"}]] CompositeItem {
    [[= primary]]
    std::int32_t tenantId{};

    [[= primary]]
    std::int32_t itemId{};

    std::string label{};
};

TEST(SelectTests, GeneratesExpectedSqlSkippingIgnoredColumns) {
    constexpr auto sql{sql::selectAll<Dialect::Postgres, User>()};
    constexpr auto expected{
        "SELECT \"id\", \"username\", \"age\", \"is_active\" FROM \"users\";"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);

    constexpr auto mysqlSql{sql::selectAll<Dialect::MySql, User>()};
    constexpr auto expectedMySql{
        "SELECT `id`, `username`, `age`, `is_active` FROM `users`;"};
    static_assert(mysqlSql == expectedMySql);
    EXPECT_EQ(mysqlSql, expectedMySql);
}

TEST(SelectTests, NormalizesCvrefAndEscapesIdentifiers) {
    constexpr auto sql{sql::selectAll<Dialect::Postgres, const EscapedEntity&>()};
    constexpr auto expected{"SELECT \"col\"\"one\" FROM \"quote\"\"table\";"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);

    constexpr auto mysqlSql{sql::selectAll<Dialect::MySql, const MySqlEscapedEntity&>()};
    constexpr auto expectedMySql{"SELECT `col``one` FROM `back``tick`;"};
    static_assert(mysqlSql == expectedMySql);
    EXPECT_EQ(mysqlSql, expectedMySql);
}

TEST(SelectTests, GeneratesFindByPkSqlAndParametersForBothDialects) {
    constexpr auto singlePgSql{sql::detail::findByPkSqlFor<Dialect::Postgres, User>};
    constexpr auto expectedSinglePg{
        "SELECT \"id\", \"username\", \"age\", \"is_active\" FROM \"users\" WHERE \"id\" = $1;"};
    static_assert(singlePgSql == expectedSinglePg);
    EXPECT_EQ(singlePgSql, expectedSinglePg);

    const auto singlePgCmd{sql::findByPk<Dialect::Postgres, User>(42)};
    EXPECT_EQ(singlePgCmd.sql, expectedSinglePg);
    ASSERT_EQ(singlePgCmd.parameters.size(), 1U);
    EXPECT_EQ(std::get<std::int64_t>(singlePgCmd.parameters[0]), 42);

    const auto singleSqliteCmd{sql::findByPk<Dialect::Sqlite, User>(42)};
    constexpr auto expectedSingleSqlite{
        "SELECT \"id\", \"username\", \"age\", \"is_active\" FROM \"users\" WHERE \"id\" = ?;"};
    static_assert(
        sql::detail::findByPkSqlFor<Dialect::Sqlite, User> == expectedSingleSqlite);
    EXPECT_EQ(singleSqliteCmd.sql, expectedSingleSqlite);

    const auto singleMysqlCmd{sql::findByPk<Dialect::MySql, User>(42)};
    constexpr auto expectedSingleMysql{
        "SELECT `id`, `username`, `age`, `is_active` FROM `users` WHERE `id` = ?;"};
    static_assert(
        sql::detail::findByPkSqlFor<Dialect::MySql, User> == expectedSingleMysql);
    EXPECT_EQ(singleMysqlCmd.sql, expectedSingleMysql);

    constexpr auto compositeSql{sql::detail::findByPkSqlFor<Dialect::Postgres, CompositeItem>};
    constexpr auto expectedComposite{
        "SELECT \"tenantId\", \"itemId\", \"label\" FROM \"items\" "
        "WHERE \"tenantId\" = $1 AND \"itemId\" = $2;"};
    static_assert(compositeSql == expectedComposite);
    EXPECT_EQ(compositeSql, expectedComposite);

    const auto compositeCmd{sql::findByPk<Dialect::Postgres, CompositeItem>(7, 99)};
    ASSERT_EQ(compositeCmd.parameters.size(), 2U);
    EXPECT_EQ(std::get<std::int64_t>(compositeCmd.parameters[0]), 7);
    EXPECT_EQ(std::get<std::int64_t>(compositeCmd.parameters[1]), 99);
}

} // namespace
