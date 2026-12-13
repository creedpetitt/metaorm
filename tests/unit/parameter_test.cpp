#include <gtest/gtest.h>

#include <metaorm/mapping/parameter.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace {

using metaorm::Parameter;
using metaorm::detail::toParameter;

TEST(ParameterTests, ConvertsBoolAndStrings) {
    const Parameter t{toParameter(true)};
    const Parameter f{toParameter(false)};
    const Parameter s{toParameter(std::string{"hello"})};

    ASSERT_TRUE(std::holds_alternative<bool>(t));
    EXPECT_TRUE(std::get<bool>(t));

    ASSERT_TRUE(std::holds_alternative<bool>(f));
    EXPECT_FALSE(std::get<bool>(f));

    ASSERT_TRUE(std::holds_alternative<std::string>(s));
    EXPECT_EQ(std::get<std::string>(s), "hello");
}

TEST(ParameterTests, ConvertsSignedIntegersToInt64) {
    constexpr std::int8_t i8{-12};
    constexpr std::int16_t i16{32000};
    constexpr std::int32_t i32{-999999};
    constexpr std::int64_t i64{9'000'000'000'000LL};

    EXPECT_EQ(std::get<std::int64_t>(toParameter(i8)), -12);
    EXPECT_EQ(std::get<std::int64_t>(toParameter(i16)), 32000);
    EXPECT_EQ(std::get<std::int64_t>(toParameter(i32)), -999999);
    EXPECT_EQ(std::get<std::int64_t>(toParameter(i64)), 9'000'000'000'000LL);
}

TEST(ParameterTests, ConvertsFloatingPointToDouble) {
    constexpr float f{1.5F};
    constexpr double d{3.14159265358979};

    ASSERT_TRUE(std::holds_alternative<double>(toParameter(f)));
    EXPECT_DOUBLE_EQ(std::get<double>(toParameter(f)), 1.5);

    ASSERT_TRUE(std::holds_alternative<double>(toParameter(d)));
    EXPECT_DOUBLE_EQ(std::get<double>(toParameter(d)), 3.14159265358979);
}

TEST(ParameterTests, ConvertsOptionalsAndNullopt) {
    constexpr std::optional<std::int32_t> emptyInt{};
    constexpr std::optional<std::int32_t> setInt{42};
    const std::optional<std::string> emptyStr{};
    const std::optional<std::string> setStr{"metaorm"};

    EXPECT_TRUE(std::holds_alternative<std::monostate>(toParameter(emptyInt)));
    EXPECT_EQ(std::get<std::int64_t>(toParameter(setInt)), 42);

    EXPECT_TRUE(std::holds_alternative<std::monostate>(toParameter(emptyStr)));
    EXPECT_EQ(std::get<std::string>(toParameter(setStr)), "metaorm");
}

} // namespace
