#include <gtest/gtest.h>

#include <metaorm/entity/annotation.hpp>
#include <metaorm/mapping/materialize.hpp>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace metaorm;
using metaorm::detail::fromField;
using metaorm::detail::materialize;

struct FakeResult {
    std::vector<std::string> cols{};
    std::vector<std::vector<std::optional<std::string>>> data{};

    int rows() const { return static_cast<int>(data.size()); }
    int columns() const { return static_cast<int>(cols.size()); }
    std::string_view columnName(const int col) const { return cols.at(col); }
    bool isNull(const int row, const int col) const { return !data.at(row).at(col).has_value(); }
    std::string_view value(const int row, const int col) const { return *data.at(row).at(col); }
};

struct [[= table{"users"}]] User {
    [[= primary, = generated]]
    std::int64_t id{};

    std::string username{};
    std::optional<std::int32_t> age{};
    double balance{};

    [[= column{"is_active"}]]
    bool isActive{false};

    [[= ignore]]
    std::string cachedLabel{"keep_default"};
};

TEST(MaterializeTests, ParsesBooleans) {
    EXPECT_TRUE(fromField<bool>("t", false));
    EXPECT_TRUE(fromField<bool>("true", false));
    EXPECT_TRUE(fromField<bool>("1", false));
    EXPECT_FALSE(fromField<bool>("f", false));
    EXPECT_FALSE(fromField<bool>("false", false));
    EXPECT_FALSE(fromField<bool>("0", false));

    EXPECT_THROW((void)fromField<bool>("yes", false), std::runtime_error);
    EXPECT_THROW((void)fromField<bool>("", false), std::runtime_error);
}

TEST(MaterializeTests, ParsesSignedIntegersAndRejectsInvalidOrOutOfRange) {
    EXPECT_EQ(fromField<std::int8_t>("-128", false), -128);
    EXPECT_EQ(fromField<std::int16_t>("32767", false), 32767);
    EXPECT_EQ(fromField<std::int32_t>("-42", false), -42);
    EXPECT_EQ(fromField<std::int64_t>("9000000000000", false), 9'000'000'000'000LL);

    EXPECT_THROW((void)fromField<std::int16_t>("40000", false), std::runtime_error);
    EXPECT_THROW((void)fromField<std::int32_t>("12abc", false), std::runtime_error);
    EXPECT_THROW((void)fromField<std::int32_t>("12.5", false), std::runtime_error);
    EXPECT_THROW((void)fromField<std::int32_t>("", false), std::runtime_error);
}

TEST(MaterializeTests, ParsesFloatingPointAndStrings) {
    EXPECT_FLOAT_EQ(fromField<float>("1.5", false), 1.5F);
    EXPECT_DOUBLE_EQ(fromField<double>("-0.125", false), -0.125);
    EXPECT_DOUBLE_EQ(fromField<double>("1e-6", false), 1e-6);
    EXPECT_EQ(fromField<std::string>("", false), "");
    EXPECT_EQ(fromField<std::string>("alice", false), "alice");

    EXPECT_THROW((void)fromField<double>("abc", false), std::runtime_error);
    EXPECT_THROW((void)fromField<double>("1.5x", false), std::runtime_error);
}

TEST(MaterializeTests, HandlesNullAndOptionals) {
    EXPECT_EQ(fromField<std::optional<std::int32_t>>("", true), std::nullopt);
    EXPECT_EQ(fromField<std::optional<std::int32_t>>("27", false), 27);
    EXPECT_EQ(fromField<std::optional<std::string>>("", true), std::nullopt);
    EXPECT_EQ(fromField<std::optional<std::string>>("", false), "");

    EXPECT_THROW((void)fromField<std::int32_t>("", true), std::runtime_error);
    EXPECT_THROW((void)fromField<std::string>("", true), std::runtime_error);
    EXPECT_THROW((void)fromField<bool>("", true), std::runtime_error);
}

TEST(MaterializeTests, MaterializesRowsMatchingColumnsByNameInAnyOrder) {
    const FakeResult res{
        .cols = {"is_active", "age", "username", "balance", "id"},
        .data = {
            {"t", "30", "alice", "123.75", "1"},
            {"f", std::nullopt, "", "-0.5", "2"}
        }
    };

    const auto users{materialize<User>(res)};
    ASSERT_EQ(users.size(), 2U);

    EXPECT_EQ(users[0].id, 1);
    EXPECT_EQ(users[0].username, "alice");
    EXPECT_EQ(users[0].age, 30);
    EXPECT_DOUBLE_EQ(users[0].balance, 123.75);
    EXPECT_TRUE(users[0].isActive);
    EXPECT_EQ(users[0].cachedLabel, "keep_default");

    EXPECT_EQ(users[1].id, 2);
    EXPECT_EQ(users[1].username, "");
    EXPECT_EQ(users[1].age, std::nullopt);
    EXPECT_DOUBLE_EQ(users[1].balance, -0.5);
    EXPECT_FALSE(users[1].isActive);
    EXPECT_EQ(users[1].cachedLabel, "keep_default");
}

TEST(MaterializeTests, HandlesEmptyResultAndMissingColumnError) {
    const FakeResult emptyRes{
        .cols = {"id", "username", "age", "balance", "is_active"},
        .data = {}
    };
    EXPECT_TRUE(materialize<User>(emptyRes).empty());

    const FakeResult missingColRes{
        .cols = {"id", "username"},
        .data = {}
    };
    EXPECT_THROW((void)materialize<User>(missingColRes), std::runtime_error);
}

} // namespace
