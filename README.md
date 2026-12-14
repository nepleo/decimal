# decimal

[![CI](https://github.com/nepleo/decimal/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/nepleo/decimal/actions/workflows/ci.yml?query=branch%3Amain)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-245c97)](CMakeLists.txt)
[![Header only](https://img.shields.io/badge/header--only-decimal.h-087e73)](include/decimal/decimal.h)
[![MIT](https://img.shields.io/badge/license-MIT-d5a028)](LICENSE)

A single C++17 header for arbitrary-precision decimal arithmetic. Parse decimal text exactly, keep meaningful trailing zeros, and choose how division and rounding work.

单头文件的 C++17 任意精度十进制库。支持精确解析十进制文本、保留末尾零，以及按小数位数或有效数字舍入。

## Example / 示例

Three items at 19.99 each, with 7.5% tax rounded once to cents using half-even rounding.  
单价 19.99，购买三件。按 7.5% 计税，税额用“最接近，遇半取偶”舍入到分。

```cpp
#include <decimal/decimal.h>
#include <iostream>

int main() {
  const decimal subtotal = decimal("19.99").multiply(decimal(3));
  const decimal tax = subtotal.multiply(decimal("0.075")).set_scale(2, round_mode::HALF_EVEN);
  std::cout << subtotal.add(tax).to_plain_string() << '\n';  // 64.47
}
```

Use strings for exact decimal literals. `decimal(0.1)` preserves the exact value of the binary `double`.  
精确输入请用 `decimal("0.1")`。传入 `double` 时，构造函数会保留该二进制浮点数的实际值。

Construct numbers explicitly, including function arguments. Use `decimal price(42)` or `price.add(decimal(3))`.<br>
数值类型需要显式构造。原来的 `decimal price = 42` 和 `price.add(3)` 请分别改为 `decimal price(42)` 和 `price.add(decimal(3))`。

| Task / 场景 | Expression / 调用 | Result / 结果 |
| --- | --- | --- |
| Cents / 分转元 | `decimal::value_of(12345, 2)` | `123.45` |
| Exact division / 精确除法 | `decimal(1).divide(decimal(8))` | `0.125` |
| Two decimal places / 保留两位小数 | `decimal(1).divide(decimal(8), 2, round_mode::HALF_EVEN)` | `0.12` |
| Six significant digits / 六位有效数字 | `decimal(2).divide(decimal(3), math_context(6, round_mode::HALF_UP))` | `0.666667` |
| Beyond int64 / 超过 64 位整数 | `decimal("9223372036854775807").add(decimal(1))` | `9223372036854775808` |
| Numeric comparison / 比较数值 | `decimal("2.0").compare_to(decimal("2.00"))` | `0` |
| Same value and scale / 数值和标度均相同 | `decimal("2.0").equals(decimal("2.00"))` | `false` |

Exact division throws `std::runtime_error` for non-terminating quotients such as 1/3. Specify a scale and rounding mode or a `math_context` for these cases.  
精确除法遇到 1/3 这样的无限循环小数会抛出 `std::runtime_error`。可显式指定小数位数和舍入模式，或传入 `math_context`。

## Build / 使用

Add `include/` to the include path. Use GCC or Clang (including AppleClang) with C++17 and native 128-bit integers. No runtime library is required.  
将 `include/` 加入头文件搜索路径。编译器需支持 C++17 和原生 128 位整数，可用 GCC、Clang 或 AppleClang。无需额外链接 decimal 库。

```cmake
add_subdirectory(path/to/decimal)
target_link_libraries(my_app PRIVATE decimal::decimal)
```

For an installed package, replace `add_subdirectory(...)` with `find_package(decimal CONFIG REQUIRED)`.  
使用已安装的 CMake 包时，将第一行换成 `find_package(decimal CONFIG REQUIRED)`。

## Benchmarks / 性能对比

[Google Benchmark source / 基准源码](benchmark/decimal.cc) · [CMake](benchmark/CMakeLists.txt)

The unscaled integer determines storage. For example, `1.000000000000000000` fits in `int64_t`, while `1.0000000000000000000` needs a `bigint`. Both represent one.  
存储方式取决于去掉小数点后的整数。同样是 1，保留 18 位小数时系数是 10¹⁸，保留 19 位时则是 10¹⁹。后者需要动态分配大整数的存储空间。

| Filter / 分组 | Inputs → result / 输入 → 结果 | Example / 示例 |
| --- | --- | --- |
| `Compact/` | `int64` → `int64` | `123.75 × 2.5` |
| `Inflated/` | `bigint` → `bigint` | 30-digit × 26-digit / 30 位数乘 26 位数 |
| `Mixed/` | `bigint`, `int64` → `bigint` | 30-digit ÷ 2.5 / 30 位数除以 2.5 |
| `Promote/` | `int64`, `int64` → `bigint` | `9223372036854775807 + 2` |
| `Demote/` | `bigint` → `int64` | Round to 16 significant digits / 舍入到 16 位有效数字 |

The benchmark checks the storage of decimal operands and results before timing. `INT64_MIN` is reserved as the `INFLATED` sentinel.  
计时前会检查十进制操作数和结果的实际存储方式。`INT64_MIN` 是 `INFLATED` 标记，该值也走大整数路径。

### Cross-library (ns/op, lower is better) / 三方对比

2026-12-13 · Apple M1 Pro · macOS 13.7.8 · Boost.Decimal 1.93.0 · Java BigDecimal

![Mean time for parsing, formatting, addition and subtraction by storage type](benchmark/comparison.svg)

Each group of three bars has its own scale. The table reports mean **ns/op** from Google Benchmark (CPU time) and JMH (elapsed time). Boost uses fixed precision, so some products are rounded.<br>
每组三根柱子共用一个刻度。表中为每次操作的平均纳秒数，C++ 取 Google Benchmark 的 CPU 时间，Java 取 JMH 的耗时。Boost 使用固定精度，部分乘积会舍入。

| Op | decimal | Boost.Decimal | Java BigDecimal |
| --- | ---: | ---: | ---: |
| `Compact/Abs` | 2.41 | 0.57 | 1.91 |
| `Compact/Add` | 4.87 | 4.79 | 4.26 |
| `Compact/Cube` | 101.31 | 15.95 | 15.65 |
| `Compact/Divide` | 37.81 | 16.12 | 35.14 |
| `Compact/DivideBy7` | 29.60 | 16.05 | 29.71 |
| `Compact/Floor` | 15.94 | 1.73 | 4.18 |
| `Compact/Format` | 24.96 | 20.62 | 18.51 |
| `Compact/Less` | 3.44 | 2.93 | 2.47 |
| `Compact/Multiply` | 3.82 | 4.22 | 3.23 |
| `Compact/Negate` | 2.02 | 0.36 | 2.75 |
| `Compact/Parse` | 9.25 | 19.32 | 14.68 |
| `Compact/Remainder` | 91.96 | 4.90 | 55.37 |
| `Compact/Round` | 6.39 | 24.19 | 4.09 |
| `Compact/ScaleBy100` | 2.10 | 1.23 | 2.82 |
| `Compact/Sqrt` | 4538.43 | 17.50 | 1218.65 |
| `Compact/Subtract` | 5.96 | 4.95 | 4.39 |
| `Compact/ToLong` | 46.90 | 6.01 | 6.94 |
| `Demote/Round` | 335.67 | 205.86 | 80.25 |
| `Inflated/Abs` | 30.62 | 1.05 | 3.38 |
| `Inflated/Add` | 112.62 | 6.91 | 23.87 |
| `Inflated/Cube` | 459.63 | 78.13 | 65.63 |
| `Inflated/Divide` | 22242.84 | 82.14 | 4335.80 |
| `Inflated/Floor` | 162.37 | 8.37 | 44.12 |
| `Inflated/Format` | 374.43 | 131.12 | 332.46 |
| `Inflated/Less` | 3.18 | 4.92 | 2.60 |
| `Inflated/Multiply` | 94.45 | 25.38 | 22.78 |
| `Inflated/Negate` | 29.49 | 0.57 | 5.31 |
| `Inflated/Parse` | 266.42 | 97.48 | 161.52 |
| `Inflated/Remainder` | 23760.83 | 25.63 | 5002.99 |
| `Inflated/Round` | 166.51 | 134.30 | 47.62 |
| `Inflated/ScaleBy100` | 24.48 | 1.08 | 3.06 |
| `Inflated/Sqrt` | 6952.45 | 37.12 | 2729.56 |
| `Inflated/Subtract` | 160.89 | 6.88 | 23.35 |
| `Mixed/Add` | 37.54 | 10.82 | 13.93 |
| `Mixed/Divide` | 1931.72 | 101.90 | 269.37 |
| `Mixed/Multiply` | 79.40 | 32.24 | 15.24 |
| `Mixed/Subtract` | 38.78 | 11.25 | 13.19 |
| `Promote/Add` | 76.85 | 12.86 | 9.17 |
| `Promote/Multiply` | 90.28 | 11.88 | 10.67 |

To run a subset, install Google Benchmark and filter by storage and operation.<br>
安装 Google Benchmark 后，可按存储方式和操作筛选用例。

```sh
cmake -S . -B build/bench -DCMAKE_BUILD_TYPE=Release -DDECIMAL_BUILD_BENCHMARKS=ON
cmake --build build/bench --target decimal_benchmarks --parallel
build/bench/benchmark/decimal_benchmarks --benchmark_filter='^(Compact|Inflated)/(Add|Multiply)$'
```
