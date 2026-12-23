#!/bin/sh
# Dich tests/*.kpl sang RV32IM, chay tren RARS, so stdout voi may ngan xep.
cd "$(dirname "$0")" || exit 1

JAVA="${JAVA:-java}"
RARS_JAR="${RARS_JAR:-../rars/rars.jar}"

if [ ! -f "$RARS_JAR" ]; then
  echo "Khong thay RARS: $RARS_JAR"
  exit 1
fi

mkdir -p tests/asm tests/got
fail=0

run_one() {
  name=$1
  input=$2
  ./kplc "tests/$name.kpl" "tests/asm/$name.s" > /dev/null
  if [ "$input" = "-" ]; then
    "$JAVA" -jar "$RARS_JAR" nc "tests/asm/$name.s" > "tests/got/$name.txt"
  else
    printf '%s' "$input" | "$JAVA" -jar "$RARS_JAR" nc "tests/asm/$name.s" > "tests/got/$name.txt"
  fi
  python3 - "$name" << 'PY'
import pathlib, sys
name = sys.argv[1]
got = pathlib.Path("tests/got/%s.txt" % name).read_bytes()
suffix = b"\nProgram terminated by calling exit\n"
if got.endswith(suffix):
    got = got[:-len(suffix)]
    pathlib.Path("tests/got/%s.txt" % name).write_bytes(got)
exp = pathlib.Path("tests/expected-run/%s.txt" % name).read_bytes()
if got == exp:
    print("%s: OK" % name)
else:
    print("%s: DIFFERENT" % name)
    print("  got:", got)
    print("  exp:", exp)
    sys.exit(1)
PY
  if [ $? -ne 0 ]; then
    fail=1
  fi
}

run_one example1 -
run_one example2 -
run_one example3 "abcd"
run_one example4 "3 10 20 30
n
"
run_one example5 -
run_one example6 -
run_one example7 -
run_one example8 "2 2 2
1 2 3 4 5 6 7 8
"
run_one example9 "5 3
"
run_one swap -
run_one sum -

if [ "$fail" -ne 0 ]; then
  echo "Co test lech ket qua."
  exit 1
fi
echo "Tat ca test khop may ngan xep."
