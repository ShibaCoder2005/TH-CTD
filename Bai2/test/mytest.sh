#! /bin/bash
DIR="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$DIR/.." && pwd)"
SCANNER="$ROOT/bai1/scanner"
TEST="$ROOT/test"

if [ ! -x "$SCANNER" ]; then
  echo "Chua build Bài 1. Chạy: make -C \"$ROOT/bai1\""
  exit 1
fi

"$SCANNER" "$TEST/example1.kpl" | diff "$TEST/result1.txt" -
"$SCANNER" "$TEST/example2.kpl" | diff "$TEST/result2.txt" -
"$SCANNER" "$TEST/example3.kpl" | diff "$TEST/result3.txt" -
"$SCANNER" "$TEST/example4.kpl" | diff "$TEST/result4.txt" -
"$SCANNER" "$TEST/example5.kpl" | diff "$TEST/result5.txt" -
"$SCANNER" "$TEST/example6.kpl" | diff "$TEST/result6.txt" -
"$SCANNER" "$TEST/example7.kpl" | diff "$TEST/result7.txt" -

echo "Bai 1: all tests passed."
