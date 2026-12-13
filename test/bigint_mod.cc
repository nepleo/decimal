#include <gtest/gtest.h>

#include <decimal/decimal.h>

#include <cstdint>
#include <random>

namespace {

TEST(BigintModularPrime, GcdAndModularArithmetic) {
  EXPECT_EQ(bigint("48").gcd(bigint("18")).to_string(), "6");
  EXPECT_EQ(bigint("-48").gcd(bigint("18")).to_string(), "6");
  EXPECT_EQ(bigint("0").gcd(bigint("0")).to_string(), "0");
  EXPECT_EQ(bigint("0").gcd(bigint("18")).to_string(), "18");
  EXPECT_EQ(bigint("18").gcd(bigint("0")).to_string(), "18");
  EXPECT_EQ(bigint("-18").gcd(bigint("0")).to_string(), "18");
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

TEST(BigintModularPrime, MorePrimeAndModPaths) {
  EXPECT_FALSE(bigint::ONE.is_probable_prime(10));
  EXPECT_FALSE(bigint::ZERO.is_probable_prime(10));
  EXPECT_TRUE(bigint("-7").is_probable_prime(10));  // uses magnitude
  EXPECT_TRUE(bigint("3").is_probable_prime(0));  // certainty <= 0 short-circuit
  EXPECT_EQ(bigint("8").next_probable_prime().to_string(), "11");
  EXPECT_EQ(bigint("1").next_probable_prime().to_string(), "2");
  EXPECT_EQ(bigint("2").next_probable_prime().to_string(), "3");

  std::mt19937_64 random(7);
  EXPECT_EQ(bigint::small_prime(10, 50, random).bit_length(), 10);
  EXPECT_TRUE(bigint::small_prime(20, 40, random).is_probable_prime(40));

  EXPECT_EQ(bigint("0").mod_pow(bigint("5"), bigint("9")).to_string(), "0");
  EXPECT_EQ(bigint("5").mod_pow(bigint("0"), bigint("9")).to_string(), "1");
  EXPECT_EQ(bigint("5").mod_pow(bigint("1"), bigint("9")).to_string(), "5");
  EXPECT_EQ(bigint("-5").mod(bigint("3")).to_string(), "1");
  EXPECT_EQ(bigint("100").gcd(bigint("0")).to_string(), "100");
  EXPECT_EQ(bigint("0").gcd(bigint("100")).to_string(), "100");
  EXPECT_EQ(bigint("0").gcd(bigint("0")).to_string(), "0");
}

TEST(BigintModularPrime, InverseEvenModulusAndSmallPrimes) {
  EXPECT_EQ(bigint("3").mod_inverse(bigint::ONE).to_string(), "0");
  EXPECT_EQ(bigint("1").mod_inverse(bigint("7")).to_string(), "1");
  EXPECT_EQ(bigint("8").mod_inverse(bigint("15")).to_string(), "2");
  EXPECT_EQ(bigint("7").mod_inverse(bigint("60")).to_string(), "43");
  EXPECT_THROW(bigint("3").mod_inverse(bigint("-5")), std::runtime_error);
  EXPECT_EQ(bigint("5").mod_pow(bigint::ZERO, bigint::ONE).to_string(), "0");
  EXPECT_EQ(bigint::ONE.mod_pow(bigint("9"), bigint::ONE).to_string(), "0");
  EXPECT_EQ(bigint("-1").mod_pow(bigint("2"), bigint("9")).to_string(), "1");
  EXPECT_THROW(bigint("0").mod_pow(bigint("-1"), bigint("9")), std::runtime_error);

  std::mt19937_64 random(3);
  EXPECT_EQ(bigint::small_prime(4, 30, random).bit_length(), 4);
  EXPECT_TRUE(bigint::probable_prime(8, random).is_probable_prime(20));
  const bigint past = bigint::ONE.shift_left(95).subtract(bigint("100"));
  EXPECT_GE(past.next_probable_prime().bit_length(), 95);
}

TEST(BigintModularPrime, CertaintyBucketsAndJacobi) {
  std::mt19937_64 random(11);
  for (int bits : {120, 300, 600, 900, 1100}) {
    const bigint odd = bigint::ONE.shift_left(bits).add(bigint::ONE);
    (void)odd.prime_to_certainty(1, &random);
  }
  for (int p : {1, 2, 4, 8, 12, -1, -2, -4, 6, 15, 21, 0}) {
    for (const char* n : {"3", "5", "7", "9", "11", "13", "15", "17", "21"}) {
      const int symbol = bigint::jacobi_symbol(p, bigint(n));
      EXPECT_GE(symbol, -1);
      EXPECT_LE(symbol, 1);
    }
  }
  const bigint wide_mod = bigint::ONE.shift_left(64).subtract(bigint::ONE);
  EXPECT_GE(bigint::lucas_lehmer_sequence(5, bigint("30"), wide_mod).signum(), 0);
  EXPECT_GE(bigint::lucas_lehmer_sequence(-7, bigint("18"), bigint("18446744073709551615")).signum(), 0);
  EXPECT_EQ(bigint::jacobi_symbol(0, bigint("15")), 0);
  EXPECT_EQ(bigint::jacobi_symbol(1, bigint("7")), 1);
  EXPECT_EQ(bigint::jacobi_symbol(4, bigint("7")), 1);
  EXPECT_EQ(bigint::jacobi_symbol(8, bigint("7")), 1);
  EXPECT_EQ(bigint::jacobi_symbol(2, bigint("7")), 1);
  EXPECT_EQ(bigint::jacobi_symbol(5, bigint("9")), 1);
  EXPECT_EQ(bigint::jacobi_symbol(11, bigint("15")), -1);
  EXPECT_EQ(bigint::jacobi_symbol(9, bigint("15")), 0);
}

}  // namespace
