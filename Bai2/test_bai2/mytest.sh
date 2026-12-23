#! /bin/bash
DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$DIR/.." && pwd)"
SCANNER="$ROOT/bai2/scanner"
TEST="$ROOT/test"
TEST2="$ROOT/test_bai2"

if [ ! -x "$SCANNER" ]; then
  echo "Chua build Bài 2. Chạy: make -C \"$ROOT/bai2\""
  exit 1
fi

"$SCANNER" "$TEST/example1.kpl" | diff "$TEST/result1.txt" -
"$SCANNER" "$TEST/example2.kpl" | diff "$TEST/result2.txt" -
"$SCANNER" "$TEST/example3.kpl" | diff "$TEST/result3.txt" -
"$SCANNER" "$TEST/example4.kpl" | diff "$TEST/result4.txt" -
"$SCANNER" "$TEST/example5.kpl" | diff "$TEST/result5.txt" -
"$SCANNER" "$TEST/example6.kpl" | diff "$TEST/result6.txt" -
"$SCANNER" "$TEST/example7.kpl" | diff "$TEST2/result7_bai2.txt" -

"$SCANNER" "$TEST2/example_bai2.kpl" | diff "$TEST2/result_bai2.txt" -
"$SCANNER" "$TEST2/example_string.kpl" | diff "$TEST2/result_string.txt" -
"$SCANNER" "$TEST2/example_repeat.kpl" | diff "$TEST2/result_repeat.txt" -
"$SCANNER" "$TEST2/example_linecomment.kpl" | diff "$TEST2/result_linecomment.txt" -
"$SCANNER" "$TEST2/example_power_mod.kpl" | diff "$TEST2/result_power_mod.txt" -

echo "Bai 2: all tests passed."
