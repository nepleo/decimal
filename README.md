# decimal

[![CI](https://github.com/nepleo/decimal/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/nepleo/decimal/actions/workflows/ci.yml?query=branch%3Amain)
[![Last commit](https://img.shields.io/github/last-commit/nepleo/decimal/main)](https://github.com/nepleo/decimal/commits/main/)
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
  const auto subtotal = decimal("19.99").multiply(decimal(3));
  const auto tax = subtotal.multiply(decimal("0.075")).set_scale(2, round_mode::HALF_EVEN);
  std::cout << subtotal.add(tax).to_plain_string() << '\n';  // 64.47
}
```

Use strings for exact decimal literals. `decimal(0.1)` preserves the exact value of the binary `double`.  
精确输入请用 `decimal("0.1")`。传入 `double` 时，构造函数会保留该二进制浮点数的实际值。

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

