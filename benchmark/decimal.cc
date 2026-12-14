#include <benchmark/benchmark.h>

#include <decimal/decimal.h>

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {

using std::size_t;
using Text = std::array<std::string, 4>;
using Values = std::array<decimal, 4>;
enum class Storage { Compact, Inflated };

void check_storage(const decimal& value, Storage expected, const std::string& name) {
  if ((value.int_compact_ == decimal::INFLATED) != (expected == Storage::Inflated)) {
    throw std::logic_error(name + " used unexpected storage for " + value.to_plain_string());
  }
}

Values inputs(const Text& text, Storage storage) {
  Values result;
  for (size_t i = 0; i < text.size(); ++i) {
    result[i] = decimal(text[i]);
    check_storage(result[i], storage, "input");
  }
  return result;
}

// Validate every decimal result before timing, including in Release builds.
template <class Operation>
void measure(const std::string& name, Storage output, const Operation& operation) {
  if constexpr (std::is_same_v<std::invoke_result_t<Operation, size_t>, decimal>) {
    for (size_t i = 0; i < std::tuple_size_v<Values>; ++i) check_storage(operation(i), output, name);
  }
  benchmark::RegisterBenchmark(name.c_str(), [operation](benchmark::State& state) {
    size_t i = 0;
    for (auto _ : state) {
      auto result = operation(i++ % std::tuple_size_v<Values>);
      benchmark::DoNotOptimize(result);
    }
  });
}

void same_storage(const std::string& prefix, Storage storage, const Text& text, const Values& a, const Values& b) {
  measure(prefix + "Parse", storage, [&](size_t i) { return decimal(text[i]); });
  measure(prefix + "Format", storage, [&](size_t i) { return a[i].to_plain_string(); });
  measure(prefix + "Add", storage, [&](size_t i) { return a[i].add(b[i]); });
  measure(prefix + "Subtract", storage, [&](size_t i) { return a[i].subtract(b[i]); });
  measure(prefix + "Multiply", storage, [&](size_t i) { return a[i].multiply(b[i]); });
  measure(prefix + "Divide", storage, [&](size_t i) { return a[i].divide(b[i]); });
  measure(prefix + "Remainder", storage, [&](size_t i) { return a[i].remainder(b[i]); });
  measure(prefix + "Less", storage, [&](size_t i) { return a[i].compare_to(b[i]) < 0; });
  measure(prefix + "Abs", storage, [&](size_t i) { return a[i].abs(); });
  measure(prefix + "Negate", storage, [&](size_t i) { return a[i].negate(); });
  measure(prefix + "Floor", storage, [&](size_t i) { return a[i].set_scale(0, round_mode::FLOOR); });
  measure(prefix + "ScaleBy100", storage, [&](size_t i) { return a[i].scale_by_power_of_ten(2); });
  measure(prefix + "Cube", storage, [&](size_t i) { return a[i].pow(3); });
  measure(prefix + "Round", storage, [&](size_t i) { return a[i].set_scale(1, round_mode::HALF_EVEN); });

  Values positive;
  for (size_t i = 0; i < a.size(); ++i) positive[i] = a[i].abs();
  const math_context mc(storage == Storage::Compact ? 16 : 34, round_mode::HALF_EVEN);
  measure(prefix + "Sqrt", storage, [positive, mc](size_t i) { return positive[i].sqrt(mc); });
}

}  // namespace

int main(int argc, char** argv) {
  benchmark::Initialize(&argc, argv);
  if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;

  constexpr auto compact = Storage::Compact;
  constexpr auto inflated = Storage::Inflated;
  const Text small = {"123.75", "-18.75", "5.25", "-101.5"};
  const auto a = inputs(small, compact);
  const auto b = inputs({"2.5", "1.25", "0.5", "4"}, compact);
  same_storage("Compact/", compact, small, a, b);
  const decimal seven(7);
  const math_context mc(16, round_mode::HALF_EVEN);
  measure("Compact/ToLong", compact, [&](size_t i) { return a[i].to_long(); });
  measure("Compact/DivideBy7", compact, [&](size_t i) { return a[i].divide(seven, mc); });

  // Both operands use bigint. Divisors contain only factors of 2 and 5 so exact division terminates.
  const Text large = {"1234567890123456789012345678.91", "-9876543210987654321098765432.15",
                      "3141592653589793238462643383.27", "-2718281828459045235360287471.35"};
  const auto x = inputs(large, inflated);
  const auto y = inputs({"25000000000000000000000000", "12500000000000000000000000",
                         "5000000000000000000000000", "40000000000000000000000000"}, inflated);
  same_storage("Inflated/", inflated, large, x, y);

  measure("Mixed/Add", inflated, [&](size_t i) { return x[i].add(b[i]); });
  measure("Mixed/Subtract", inflated, [&](size_t i) { return x[i].subtract(b[i]); });
  measure("Mixed/Multiply", inflated, [&](size_t i) { return x[i].multiply(b[i]); });
  measure("Mixed/Divide", inflated, [&](size_t i) { return x[i].divide(b[i]); });

  const auto u = inputs({"9223372036854775807", "-9223372036854775806", "9223372036854775805",
                         "-9223372036854775804"}, compact);
  const auto v = inputs({"2", "-3", "4", "-5"}, compact);
  measure("Promote/Add", inflated, [&](size_t i) { return u[i].add(v[i]); });
  measure("Promote/Multiply", inflated, [&](size_t i) { return u[i].multiply(v[i]); });
  measure("Demote/Round", compact, [&](size_t i) { return x[i].round(mc); });

  benchmark::RunSpecifiedBenchmarks();
  benchmark::Shutdown();
}
