#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <random>

namespace {

TEST(BigintModularPrime, GcdAndModularArithmetic) {
  EXPECT_EQ(bigint("48").gcd(bigint("18")).to_string(), "6");
  EXPECT_EQ(bigint("-48").gcd(bigint("18")).to_string(), "6");
  EXPECT_EQ(bigint("-13").mod(bigint("5")).to_string(), "2");
  EXPECT_EQ(bigint("3").mod_inverse(bigint("11")).to_string(), "4");
  EXPECT_EQ(bigint("4").mod_pow(bigint("13"), bigint("497")).to_string(), "445");
  EXPECT_EQ(bigint("3").mod_pow(bigint("5"), bigint("56")).to_string(), "19");
  EXPECT_EQ(bigint("2").mod_pow(bigint("-1"), bigint("5")).to_string(), "3");
  EXPECT_EQ(bigint("12345678901234567890").mod_uint32(UINT32_C(97)), UINT32_C(3));
  EXPECT_THROW(bigint("2").mod(bigint("-5")), std::runtime_error);
  EXPECT_THROW(bigint("2").mod_inverse(bigint("4")), std::runtime_error);
  EXPECT_THROW(bigint("2").mod_pow(bigint("3"), bigint("0")), std::runtime_error);
}

TEST(BigintModularPrime, Primes) {
  EXPECT_TRUE(bigint("2").is_probable_prime(100));
  EXPECT_TRUE(bigint("104729").is_probable_prime(100));
  EXPECT_FALSE(bigint("104730").is_probable_prime(100));
  EXPECT_EQ(bigint("100").next_probable_prime().to_string(), "101");
  EXPECT_EQ(bigint("104729").next_probable_prime().to_string(), "104743");

  std::mt19937_64 random(UINT64_C(0x5eed));
  const bigint prime = bigint::probable_prime(80, random);
  EXPECT_EQ(prime.bit_length(), 80);
  EXPECT_TRUE(prime.is_probable_prime(100));
  EXPECT_THROW(bigint::probable_prime(1, random), std::runtime_error);
  EXPECT_THROW(bigint("-2").next_probable_prime(), std::runtime_error);
}

TEST(BigintModularPrime, SieveAndLucasChecks) {
  EXPECT_EQ(bigint::get_prime_search_len(100), 320);
  EXPECT_EQ(bigint::small_prime_product().to_string(), "152125131763605");
  EXPECT_TRUE(bigint("101").passes_lucas_lehmer());
  EXPECT_EQ(bigint::lucas_lehmer_sequence(5, bigint("10"), bigint("101")).to_string(), "55");
  std::mt19937_64 random(42);
  const auto prime = bigint::large_prime(100, 64, random);
  EXPECT_EQ(prime.bit_length(), 100);
  EXPECT_TRUE(prime.is_odd());
  EXPECT_TRUE(prime.prime_to_certainty(80, &random));
}

}  // namespace
