#!/bin/sh
# Với mỗi chương trình trong tests/: chạy mã chuẩn trên máy ngăn xếp (kplrun),
# chạy mã RISC-V trên RARS, rồi so sánh hai kết quả.
cd "$(dirname "$0")" || exit 1
JAVA=${JAVA:-java}
RARS_JAR=${RARS_JAR:-../../rars/rars.jar}

[ -f "$RARS_JAR" ] || { echo "Không thấy RARS: $RARS_JAR"; exit 1; }

# Dữ liệu vào của các test có nhập
input() {
  case $1 in
    example3) printf 'abcd' ;;
    example4) printf '3 10 20 30\nn\n' ;;
    example8) printf '2 2 2\n1 2 3 4 5 6 7 8\n' ;;
    example9) printf '5 3\n' ;;
  esac
}

mkdir -p tests/asm tests/got
fail=0
for code in tests/expected/*; do
  name=$(basename "$code")
  ./kplc "tests/$name.kpl" "tests/asm/$name.s"
  input "$name" | ./kplrun "$code" > "tests/got/$name.vm"
  input "$name" | "$JAVA" -jar "$RARS_JAR" nc "tests/asm/$name.s" > "tests/got/$name.riscv"
  # Một số bản RARS tự in thêm một dòng khi thoát, dòng đó không tính là sai khác
  { cat "tests/got/$name.vm"; printf '\nProgram terminated by calling exit\n'; } > tests/got/with_note
  if cmp -s "tests/got/$name.vm" "tests/got/$name.riscv" ||
     cmp -s tests/got/with_note "tests/got/$name.riscv"; then
    echo "$name: OK"
  else
    echo "$name: DIFFERENT"
    fail=1
  fi
done
exit $fail
