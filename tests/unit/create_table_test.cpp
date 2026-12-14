#include <gtest/gtest.h>

#include <metaorm/entity/annotation.hpp>
#include <metaorm/sql/create_table.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace {

using namespace metaorm;

struct [[= table{"users"}]] User {
    [[= primary, = generated]]
    std::int64_t id{};

    [[= maxLength{50}]]
    std::string username{};

    std::optional<std::int32_t> age{};

    [[= column{"is_active"}]]
    bool isActive{true};

    [[= ignore]]
    int transientCache{};
};

struct [[= table{"quote\"table"}]] CompositeKeyItem {
    [[= primary]]
    std::int32_t tenantId{};

    [[= primary, = column{"item\"id"}]]
    std::int32_t itemId{};

    double price{};
};

struct ScalarTypes {
    std::int16_t smallVal{};
    std::int32_t intVal{};
    std::int64_t bigVal{};
    float realVal{};
    double doubleVal{};
    bool boolVal{};
    std::string textVal{};
};

struct MySqlScalarTypes {
    std::int8_t tinyVal{};
    std::int16_t smallVal{};
    std::int32_t intVal{};
    std::int64_t bigVal{};
    float realVal{};
    double doubleVal{};
    bool boolVal{};
    std::string textVal{};
};

TEST(CreateTableTests, GeneratesExpectedSqlForAnnotatedEntity) {
    constexpr auto sql{sql::createTable<Dialect::Postgres, User>()};
    constexpr auto expected{
        "CREATE TABLE \"users\" (\n"
        "    \"id\" BIGINT GENERATED ALWAYS AS IDENTITY,\n"
        "    \"username\" VARCHAR(50) NOT NULL,\n"
        "    \"age\" INTEGER,\n"
        "    \"is_active\" BOOLEAN NOT NULL,\n"
        "    PRIMARY KEY (\"id\")\n"
        ");"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);
}

TEST(CreateTableTests, RespectsIfNotExistsOption) {
    constexpr auto sql{sql::createTable<Dialect::Postgres, User>({.ifNotExists = true})};
    constexpr auto expected{
        "CREATE TABLE IF NOT EXISTS \"users\" (\n"
        "    \"id\" BIGINT GENERATED ALWAYS AS IDENTITY,\n"
        "    \"username\" VARCHAR(50) NOT NULL,\n"
        "    \"age\" INTEGER,\n"
        "    \"is_active\" BOOLEAN NOT NULL,\n"
        "    PRIMARY KEY (\"id\")\n"
        ");"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);
}

TEST(CreateTableTests, HandlesCompositePrimaryKeyAndEscapedIdentifiers) {
    constexpr auto sql{sql::createTable<Dialect::Postgres, CompositeKeyItem>()};
    constexpr auto expected{
        "CREATE TABLE \"quote\"\"table\" (\n"
        "    \"tenantId\" INTEGER NOT NULL,\n"
        "    \"item\"\"id\" INTEGER NOT NULL,\n"
        "    \"price\" DOUBLE PRECISION NOT NULL,\n"
        "    PRIMARY KEY (\"tenantId\", \"item\"\"id\")\n"
        ");"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);
}

TEST(CreateTableTests, MapsAllSupportedScalarTypes) {
    constexpr auto sql{sql::createTable<Dialect::Postgres, ScalarTypes>()};
    constexpr auto expected{
        "CREATE TABLE \"ScalarTypes\" (\n"
        "    \"smallVal\" SMALLINT NOT NULL,\n"
        "    \"intVal\" INTEGER NOT NULL,\n"
        "    \"bigVal\" BIGINT NOT NULL,\n"
        "    \"realVal\" REAL NOT NULL,\n"
        "    \"doubleVal\" DOUBLE PRECISION NOT NULL,\n"
        "    \"boolVal\" BOOLEAN NOT NULL,\n"
        "    \"textVal\" TEXT NOT NULL\n"
        ");"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);
}

TEST(CreateTableTests, GeneratesSqliteSqlWithAutoincrementAndTypes) {
    constexpr auto sql{sql::createTable<Dialect::Sqlite, User>({.ifNotExists = true})};
    constexpr auto expected{
        "CREATE TABLE IF NOT EXISTS \"users\" (\n"
        "    \"id\" INTEGER PRIMARY KEY AUTOINCREMENT,\n"
        "    \"username\" TEXT NOT NULL,\n"
        "    \"age\" INTEGER,\n"
        "    \"is_active\" INTEGER NOT NULL\n"
        ");"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);

    constexpr auto compositeSql{sql::createTable<Dialect::Sqlite, CompositeKeyItem>()};
    constexpr auto expectedComposite{
        "CREATE TABLE \"quote\"\"table\" (\n"
        "    \"tenantId\" INTEGER NOT NULL,\n"
        "    \"item\"\"id\" INTEGER NOT NULL,\n"
        "    \"price\" REAL NOT NULL,\n"
        "    PRIMARY KEY (\"tenantId\", \"item\"\"id\")\n"
        ");"};
    static_assert(compositeSql == expectedComposite);
    EXPECT_EQ(compositeSql, expectedComposite);
}

TEST(CreateTableTests, GeneratesMySqlWithAutoIncrementAndTypes) {
    constexpr auto sql{sql::createTable<Dialect::MySql, User>({.ifNotExists = true})};
    constexpr auto expected{
        "CREATE TABLE IF NOT EXISTS `users` (\n"
        "    `id` BIGINT NOT NULL AUTO_INCREMENT,\n"
        "    `username` VARCHAR(50) NOT NULL,\n"
        "    `age` INT,\n"
        "    `is_active` BOOLEAN NOT NULL,\n"
        "    PRIMARY KEY (`id`)\n"
        ");"};
    static_assert(sql == expected);
    EXPECT_EQ(sql, expected);

    constexpr auto scalarSql{sql::createTable<Dialect::MySql, MySqlScalarTypes>()};
    constexpr auto expectedScalars{
        "CREATE TABLE `MySqlScalarTypes` (\n"
        "    `tinyVal` TINYINT NOT NULL,\n"
        "    `smallVal` SMALLINT NOT NULL,\n"
        "    `intVal` INT NOT NULL,\n"
        "    `bigVal` BIGINT NOT NULL,\n"
        "    `realVal` FLOAT NOT NULL,\n"
        "    `doubleVal` DOUBLE NOT NULL,\n"
        "    `boolVal` BOOLEAN NOT NULL,\n"
        "    `textVal` TEXT NOT NULL\n"
        ");"};
    static_assert(scalarSql == expectedScalars);
    EXPECT_EQ(scalarSql, expectedScalars);

    constexpr auto compositeSql{sql::createTable<Dialect::MySql, CompositeKeyItem>()};
    constexpr auto expectedComposite{
        "CREATE TABLE `quote\"table` (\n"
        "    `tenantId` INT NOT NULL,\n"
        "    `item\"id` INT NOT NULL,\n"
        "    `price` DOUBLE NOT NULL,\n"
        "    PRIMARY KEY (`tenantId`, `item\"id`)\n"
        ");"};
    static_assert(compositeSql == expectedComposite);
    EXPECT_EQ(compositeSql, expectedComposite);
}

} // namespace
