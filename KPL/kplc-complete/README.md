# KPL Compiler – Bài tập lớn: Sinh mã RISC-V

Gồm hai chương trình:

- **`kplc`** – trình biên dịch KPL: dịch file `.kpl` sang hợp ngữ RISC-V (RV32IM), chạy trên RARS.
- **`kplrun`** – máy ảo: máy ngăn xếp gốc, chạy các file mã chuẩn trong `tests/expected/` để đối chiếu.

`HUONG_DAN.pdf` là tài liệu của Bài 5 (máy ngăn xếp), không mô tả phần RISC-V.

## Biên dịch

Linux / macOS (cần `gcc` và `make`):

```
make            # tạo kplc và kplrun
make test RARS_JAR=/duong/dan/rars.jar   # so kết quả RARS với kplrun trên tests/*.kpl
make clean      # xoá file .o, kplc, kplrun, file tạm của test
```

Windows: khuyến nghị dùng WSL hoặc MSYS2 rồi làm như trên. Với Dev-C++: tạo project C gồm 12 file `.c`
ở thư mục gốc để có `kplc`; mở `interpreter/new_interpreter.dev` để có máy ảo (xem `HUONG_DAN.pdf`, mục 2.3).

## Sử dụng

```
./kplc tests/example2.kpl example2.s -dump      # dịch, -dump in mã sinh ra
java -jar rars.jar nc example2.s                # chạy trên RARS
./kplrun tests/expected/example2                # chạy mã chuẩn trên máy ngăn xếp
./kplrun tests/expected/example2 -debug         # chạy từng lệnh (xem bên dưới)
./kplrun tests/expected/example2 -dump          # chỉ in mã, không chạy
```

Tuỳ chọn khác của `kplrun`: `-s=<kích thước stack>` (mặc định 2048), `-c=<kích thước mã>` (mặc định 1024).

Ở chế độ `-debug`, máy ảo in một lệnh, thực thi lệnh đó rồi chờ một phím:
`v` xem stack, `t` xem đỉnh stack, `a` tính địa chỉ tuyệt đối của (level, offset),
`m` xem giá trị ô nhớ (level, offset), `c` chạy tiếp không dừng, `h` dừng chương trình, Enter sang lệnh kế.

Lưu ý: `WRITEI` in số không có dấu cách phân cách. Trên Linux/macOS/WSL, `READC` đọc cả dấu cách hoặc
xuống dòng còn lại ngay sau số vừa nhập bằng `READI`. Trên Windows (MinGW/Dev-C++), `fflush(stdin)` trước mỗi
`READC` xoá phần dữ liệu đã gõ chưa đọc, nên hãy gõ từng ký tự rồi Enter.

## Cấu trúc mã nguồn

| File | Vai trò |
|---|---|
| `reader.c`, `charcode.c` | Đọc file nguồn, phân loại ký tự |
| `scanner.c`, `token.c` | Phân tích từ vựng |
| `parser.c` | Phân tích cú pháp đệ quy xuống, gọi kiểm tra ngữ nghĩa và sinh mã |
| `symtab.c`, `semantics.c` | Bảng ký hiệu, kiểm tra ngữ nghĩa, cấp phát offset trong stack frame |
| `codegen.c` | Sinh hợp ngữ RISC-V: mỗi hàm `gen…` in thẳng dãy lệnh tương ứng |
| `instructions.c` | Tập lệnh máy ảo gốc, `kplc` không còn dùng |
| `error.c`, `debug.c` | Báo lỗi, in bảng ký hiệu |
| `main.c` | Chương trình chính của `kplc` |
| `interpreter/` | Máy ảo `kplrun` (`VM_duongnn.c`, `main.c`, có `instructions.c/h` riêng) |

## Tổ chức stack frame

```
b+0   giá trị trả về (hàm)
b+1   dynamic link  (b của chương trình gọi)
b+2   địa chỉ trả về
b+3   static link   (base của phạm vi bao ngoài)
b+4…  tham số, rồi biến cục bộ
```

Lời gọi chương trình con: `INT 4` → đẩy các đối số → `DCT 4+n` → `CALL level, addr`.
Đầu mỗi block: `INT frameSize`. Kết thúc: `EP` (thủ tục) hoặc `EF` (hàm, giữ lại giá trị trả về trên đỉnh ngăn xếp).

## Các chương trình test

| File | Nội dung | Dữ liệu vào |
|---|---|---|
| example1 | Chương trình rỗng | – |
| example2 | Giai thừa (hàm đệ quy) | – |
| example3 | Tháp Hà Nội | 4 ký tự |
| example4 | Nhập/xuất mảng | `n`, `n` số, rồi một ký tự (`y` để lặp) |
| example5 | Khai báo hằng, kiểu, hàm rỗng | – |
| example6 | Phạm vi lồng nhau, gọi hàm/thủ tục, tham số `VAR` | – |
| example7 | Vòng lặp FOR | – |
| example8 | Mảng 3 chiều | `m n p`, rồi `m*n*p` số |
| example9 | Hàm/thủ tục lồng nhau, static link, gán giá trị trả về cho hàm bao ngoài | `t n` |

Lưu ý: trong example4, hàm `SUM` không gán `SUM := S` nên giá trị in ra không phải tổng.
Trong `INPUT`/`OUTPUT`, chỉ số chạy từ 1 đến N trong khi mảng có chỉ số 0..9, nên `N = 10` sẽ ghi tràn sang biến `N`.
Đây là lỗi có sẵn trong chương trình test, không phải lỗi của trình biên dịch – có thể dùng làm bài tập cho sinh viên.
