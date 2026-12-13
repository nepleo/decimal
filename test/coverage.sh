#!/bin/sh
# Called by the check_coverage target in the build directory.
set -eu
binary=$1
header=$2
profdata=$3
cov=$4

rm -f decimal.profraw
LLVM_PROFILE_FILE="$PWD/decimal.profraw" "$binary"
"$profdata" merge -sparse decimal.profraw -o decimal.profdata
"$cov" export "$binary" -instr-profile=decimal.profdata -format=lcov -summary-only "$header" > decimal.info

# Compare counts directly, since a percentage rounded to 100% can hide a miss.
if ! awk -F: '
  function report(name, hit, total) {
    printf "%s: %d/%d (%.2f%%)\n", name, hit, total, total ? 100 * hit / total : 0
  }
  { count[$1] += $2 }
  END {
    report("functions", count["FNH"], count["FNF"])
    report("lines", count["LH"], count["LF"])
    report("branches", count["BRH"], count["BRF"])
    exit !(count["FNF"] > 0 && count["FNH"] == count["FNF"])
  }
' decimal.info; then
  echo "Incomplete function coverage for $header" >&2
  "$cov" report "$binary" -instr-profile=decimal.profdata -show-functions "$header" |
    awk '$2 > 0 && $2 == $3 {print "Untested:", $1}' >&2
  exit 1
fi
