#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>

namespace {

std::uint64_t double_bits(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  return bits;
}

double double_from_bits(std::uint64_t bits) {
  double value = 0;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

TEST(DecimalConversion, FixedDoubleFormat) {
  struct format_case {
    std::uint64_t bits;
    const char* expected;
  };
  constexpr std::array<format_case, 14> cases = {{
      {UINT64_C(0x0000000000000000), "0.0"},
      {UINT64_C(0x8000000000000000), "-0.0"},
      {UINT64_C(0x3ff0000000000000), "1.0"},
      {UINT64_C(0x3f50624dd2f1a9fc), "0.001"},
      {UINT64_C(0x3f1a36e2eb1c432d), "1.0E-4"},
      {UINT64_C(0x416312cfe0000000), "9999999.0"},
      {UINT64_C(0x416312d000000000), "1.0E7"},
      {UINT64_C(0x44b52d02c7e14af6), "1.0E23"},
      {UINT64_C(0x0000000000000001), "4.9E-324"},
      {UINT64_C(0x7fefffffffffffff), "1.7976931348623157E308"},
      {UINT64_C(0x43da1c1272807ea1), "7.525596109301515E18"},
      {UINT64_C(0xc39b9400b0eafc2e), "-4.968035238584677E17"},
      {UINT64_C(0xc38b20417d31f0ea), "-2.443292805304231E17"},
      {UINT64_C(0x43b5ed64b744462e), "1.580029782564155E18"},
  }};
  for (const format_case& item : cases) {
    EXPECT_EQ(decimal::double_to_format_string(double_from_bits(item.bits)), item.expected);
  }
}

TEST(DecimalConversion, ShortestDoubleLayout) {
  EXPECT_EQ(decimal::normalize_shortest_double("1"), "1.0");
  EXPECT_EQ(decimal::normalize_shortest_double("-0"), "-0.0");
  EXPECT_EQ(decimal::normalize_shortest_double("0.001"), "0.001");
  EXPECT_EQ(decimal::normalize_shortest_double("0.0001"), "1.0E-4");
  EXPECT_EQ(decimal::normalize_shortest_double("1e+23"), "1.0E23");
  EXPECT_EQ(decimal::normalize_shortest_double("9999999"), "9999999.0");
  EXPECT_EQ(decimal::normalize_shortest_double("10000000"), "1.0E7");
  EXPECT_EQ(decimal::normalize_shortest_double("4.9e-324"), "4.9E-324");
}

TEST(DecimalConversion, RandomDoubleRoundTrip) {
  std::uint64_t state = UINT64_C(0x9e3779b97f4a7c15);
  for (std::int32_t i = 0; i < 20000; ++i) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    const double value = double_from_bits(state);
    if (!std::isfinite(value)) {
      continue;
    }
    const std::string text = decimal::double_to_format_string(value);
    char* end = nullptr;
    const double parsed = std::strtod(text.c_str(), &end);
    EXPECT_TRUE(end != nullptr && *end == '\0');
    EXPECT_EQ(double_bits(parsed), state);
  }
}

TEST(DecimalConversion, FloatAndLongBounds) {
  EXPECT_FLOAT_EQ(decimal("12.125").to_float(), 12.125f);
  EXPECT_EQ(decimal::long_overflow_check(decimal("-12.9")), -12);
  EXPECT_EQ(decimal::long_overflow_check(decimal("-9223372036854775808")), INT64_MIN);
  EXPECT_THROW(decimal::long_overflow_check(decimal("9223372036854775808")), std::runtime_error);
  EXPECT_EQ(decimal(INT64_MIN).to_long_exact(), INT64_MIN);
  EXPECT_EQ(decimal("9223372036854775807.0").to_long_exact(), INT64_MAX);
  EXPECT_EQ(decimal("0.000").to_long(), INT64_C(0));
  EXPECT_EQ(decimal("0.000").to_long_exact(), INT64_C(0));
  EXPECT_EQ(decimal("0.001").to_long(), INT64_C(0));
  EXPECT_EQ(decimal("1E+64").to_long(), INT64_C(0));
  EXPECT_EQ(decimal("1E+63").to_long(), decimal("1E+63").to_big_integer().long_value());
  EXPECT_EQ(decimal("-1.9").to_long(), INT64_C(-1));
  EXPECT_EQ(decimal("123456789012345678901").to_long(),
            decimal("123456789012345678901").to_big_integer().long_value());
  EXPECT_THROW(decimal("0.1").to_long_exact(), std::runtime_error);
  EXPECT_THROW(decimal("1E+20").to_long_exact(), std::runtime_error);

  EXPECT_EQ(decimal("1E+5").to_plain_string(), "100000");
  EXPECT_EQ(decimal("-2E+3").to_plain_string(), "-2000");
  EXPECT_EQ(decimal("0E+5").to_plain_string(), "0");
  EXPECT_EQ(decimal("-0.001").to_plain_string(), "-0.001");
  EXPECT_DOUBLE_EQ(decimal("12.5").to_double(), 12.5);
  EXPECT_DOUBLE_EQ(decimal("-0.25").to_float(), -0.25f);

  decimal cached("123.4500");
  EXPECT_EQ(cached.to_string(), cached.to_string());
  decimal whole("42");
  EXPECT_EQ(whole.to_string(), "42");
  decimal huge("123456789012345678901");
  EXPECT_EQ(huge.to_string(), huge.to_string());
}

TEST(DecimalConversion, FormatFailuresAndLongEdges) {
  char tiny[4];
  EXPECT_THROW(decimal::scientific_chars(tiny, tiny + 1, 1.25), std::runtime_error);
  EXPECT_THROW(decimal::scientific_chars(tiny, tiny + 2, 1.0, 1), std::runtime_error);
  EXPECT_THROW(decimal::double_to_format_string(std::numeric_limits<double>::infinity()), std::runtime_error);
  EXPECT_THROW(decimal::double_to_format_string(std::numeric_limits<double>::quiet_NaN()), std::runtime_error);
  EXPECT_EQ(decimal::normalize_shortest_double("-1.2300e+2"), "-123.0");
  EXPECT_EQ(decimal::normalize_shortest_double("000.000"), "0.0");
  EXPECT_EQ(decimal::normalize_shortest_double("-0.000"), "-0.0");
  EXPECT_EQ(decimal::normalize_shortest_double("1.2300"), "1.23");
  EXPECT_EQ(decimal::normalize_shortest_double("0.000123"), "1.23E-4");
  EXPECT_EQ(decimal::normalize_shortest_double("123000"), "123000.0");
  EXPECT_EQ(decimal::normalize_shortest_double("-4.90e-324"), "-4.9E-324");

  EXPECT_EQ(decimal("0.000").to_long(), 0);
  EXPECT_EQ(decimal("0.5").to_long(), 0);
  EXPECT_EQ(decimal("1E+64").to_long(), 0);
  EXPECT_EQ(decimal("-1E+80").to_long(), 0);
  const decimal huge_pow("1E+63");
  EXPECT_EQ(huge_pow.to_long(), huge_pow.to_big_integer().long_value());
  const decimal wide("123456789012345678901");
  EXPECT_EQ(wide.to_long(), wide.to_big_integer().long_value());
  EXPECT_EQ(wide.to_int(), static_cast<std::int32_t>(wide.to_long()));
  EXPECT_EQ(wide.unscaled_long_value(), wide.unscaled_value().long_value());
  EXPECT_THROW(wide.unscaled_long_value_exact(), std::runtime_error);
  const decimal forced(bigint::value_of(INT64_C(42)), decimal::INFLATED, 0, 0);
  EXPECT_EQ(forced.unscaled_long_value(), 42);
  EXPECT_EQ(forced.unscaled_long_value_exact(), 42);
  EXPECT_THROW(decimal("0.01").to_long_exact(), std::runtime_error);
  EXPECT_THROW(decimal("123456789012345678901").to_long_exact(), std::runtime_error);
  EXPECT_THROW(decimal("9223372036854775808").to_long_exact(), std::runtime_error);
  EXPECT_EQ(decimal("1000000000000000000.0").to_long_exact(), INT64_C(1000000000000000000));
  EXPECT_EQ(decimal::value_of(INT64_C(9900), 2).to_long_exact(), 99);
}

}  // namespace
