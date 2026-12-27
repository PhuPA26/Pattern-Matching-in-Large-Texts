# Kiểm tra race condition — code song song của TV2

Phạm vi: `searchKMPParallel` (src/search/KMPParallel.cpp), `searchKMPStreaming`
(src/search/KMPStreaming.cpp), `dotProductParallel` (src/vector/DotProductParallel.cpp).

Race condition xảy ra khi ít nhất hai luồng truy cập cùng một vùng nhớ, ít nhất một
luồng ghi, và không có đồng bộ giữa các truy cập đó. Vì vậy cách kiểm tra là:

1. **Phân tích**: liệt kê mọi biến mà vùng song song dùng, xếp vào "chỉ đọc",
   "riêng từng luồng" hoặc "ghi chung có đồng bộ". Không được có biến "ghi chung
   không đồng bộ".
2. **Test stress** (`tests/test_race_condition.cpp`): chạy lặp nhiều lần với số luồng
   vượt số lõi và so khớp chính xác với bản tuần tự.
3. **Cài lỗi có chủ đích** (mutation test): cố ý thêm race vào bản sao của code để
   chứng minh test ở bước 2 đủ nhạy để bắt được.

ThreadSanitizer không có trên Windows/MinGW, nên công cụ phát hiện race tự động được
để ở mục 6.

## 1. Phân tích dữ liệu chia sẻ

### searchKMPParallel

| Biến | Loại | Lý do an toàn |
|---|---|---|
| `text`, `pattern`, `lps` | Chia sẻ, **chỉ đọc** | Không luồng nào ghi trong vùng song song |
| `n`, `m`, `totalPositions`, `numChunks`, `chunkSize` | Chia sẻ, chỉ đọc | Hằng, tính xong trước vùng song song |
| `parts` (vector các vector) | Chia sẻ, mỗi luồng ghi **phần tử riêng** `parts[tid]` | `parts` được cấp phát đủ `threads` phần tử trước vùng song song, không bao giờ resize bên trong; mỗi luồng chỉ `push_back` vào vector của chính nó |
| `c`, `start`, `end`, `scanEnd`, biến trong `kmpScan` (`i`, `j`) | Riêng từng luồng | Khai báo trong thân vòng lặp / biến lặp của `omp for` |
| `ok` | Riêng từng luồng | Khai báo trong vùng song song |
| `error` (`std::exception_ptr`) | **Ghi chung** | Chỉ đọc/ghi trong `#pragma omp critical(kmp_parallel_error)`; sau vùng song song luồng chính mới ném lại |
| `result`, `timings` | Chỉ luồng chính ghi | Ghi **sau** khi vùng song song kết thúc |

Đồng bộ: cuối `omp for` và cuối `omp parallel` có barrier ngầm, nên khi luồng chính
nối `parts` thì mọi luồng đã ghi xong và kết quả ghi đã hiển thị cho luồng chính.

Thứ tự kết quả: `schedule(static)` không ghi chunk_size giao cho mỗi luồng một dải khối
liên tiếp theo thứ tự số hiệu luồng (chuẩn OpenMP quy định), nên nối `parts[0], parts[1], ...`
được dãy tăng dần. Đây không phải race, nhưng là giả định cần kiểm tra (đột biến M2).

### searchKMPStreaming

| Biến | Loại | Lý do an toàn |
|---|---|---|
| `filename`, `pattern`, `lps`, `n`, `m`, `totalPositions`, `numChunks` | Chia sẻ, chỉ đọc | Như trên |
| `reader` (`FileRangeReader`) | **Riêng từng luồng** | Khai báo trong vùng song song; mỗi luồng mở handle tệp riêng nên vị trí đọc (`fseek`) không bị luồng khác đổi. `FileReader.h` ghi rõ không được chia sẻ một đối tượng giữa nhiều luồng |
| `buffer` | Riêng từng luồng | Khai báo trong vùng song song, dùng lại giữa các khối của cùng luồng |
| `ok` | Riêng từng luồng | |
| `parts[tid]`, `ioSeconds[tid]` | Chia sẻ, mỗi luồng ghi phần tử riêng | Cấp phát trước vùng song song |
| `failed`, `errorMessage` | **Ghi chung** | Chỉ ghi trong `#pragma omp critical(kmp_streaming_error)`; chỉ đọc sau vùng song song |
| `result`, `timings` | Chỉ luồng chính ghi | Sau vùng song song |

Exception: exception thoát khỏi vùng song song OpenMP sẽ gọi `std::terminate`. Vì vậy
mọi exception được bắt bên trong vùng song song, lỗi đầu tiên được ghi qua `critical`,
rồi ném lại ở luồng chính.

### dotProductParallel

| Biến | Loại | Lý do an toàn |
|---|---|---|
| `A`, `B` (`a`, `b`) | Chia sẻ, chỉ đọc | |
| `n` | Chia sẻ, chỉ đọc | |
| `i` | Riêng | Biến lặp của `omp for` |
| `sum` | `reduction(+ : sum)` | Mỗi luồng cộng vào bản sao riêng khởi tạo bằng 0; OpenMP cộng các bản sao vào `sum` gốc **một lần**, có đồng bộ, ở cuối vòng lặp |

Kiểm tra kích thước (`invalid_argument`) nằm **trước** vùng song song.

### Một điểm về hiệu năng (không phải race): false sharing

Trong hai hàm KMP, các đối tượng `std::vector` trong `parts` nằm sát nhau trong bộ nhớ
(mỗi đối tượng 24 byte, nên 2–3 đối tượng chung một cache line 64 byte). Mỗi lần
`push_back` ghi con trỏ cuối của vector, nên khi có rất nhiều lần khớp, các luồng làm
mất hiệu lực cache line của nhau. Kết quả vẫn **đúng** vì mỗi luồng ghi vùng nhớ riêng,
chỉ chậm hơn. Có thể khắc phục bằng cách cho mỗi luồng dùng vector cục bộ, rồi `std::move`
vào `parts[tid]` khi xong. `ioSeconds[tid]` cũng tương tự, nhưng chỉ ghi một lần mỗi khối
nên ảnh hưởng không đáng kể.

## 2. Test stress — `tests/test_race_condition.cpp`

| Phần | Dữ liệu | Cấu hình | Tiêu chí |
|---|---|---|---|
| KMP RAM | 2 MiB × 4 bộ: dãy `a` dài + mẫu `aaa`; ngẫu nhiên {a,b} + `abab`, `aba`; toàn `a` + mẫu `a` (mọi vị trí đều khớp) | 2, 3, 4, 8, 16, 32, 64 luồng × chunk 1, 7, 4096, 65536 × 10 lần | Dãy vị trí **giống hệt** `searchKMP` |
| KMP đọc khối | 64 KiB với chunk 1, 7, 64, 4096; 2 MiB với chunk 4096, 64 Ki, 1 Mi; cùng 4 bộ dữ liệu | 7 mức luồng × 5 lần | Giống hệt `searchKMP` |
| Nhiều luồng hơn số khối | 10 byte, mẫu `aa` | 16, 64, 256 luồng | Giống hệt |
| Lỗi đọc tệp | Tệp không tồn tại | 2, 8, 32 luồng | Ném `runtime_error`, không treo/terminate |
| Tích vô hướng, số nguyên | n = 3 000 017, mọi `A[i]` khác 0 | 7 mức luồng × 30 lần | `==` tuyệt đối với bản tuần tự (số nguyên nhỏ nên mọi thứ tự cộng đều chính xác; chỉ cần mất một lần cộng là lệch) |
| Tích vô hướng, số thực | n = 3 000 017 ngẫu nhiên [-1, 1] | 7 mức luồng × 10 lần | Sai số tương đối ≤ 1e-9 |
| `timings` | Lần lặp lẻ truyền `SearchTimings*` | | Điền timings không làm sai kết quả |

Vì sao các lựa chọn này giúp lộ race:
- **Tối đa 64 luồng, nhiều hơn hẳn số CPU logic** (máy trong `results/environment.md` có 12): hệ điều hành phải liên tục tạm dừng và chạy lại luồng,
  nên các luồng xen kẽ nhau theo nhiều thứ tự khác nhau giữa các lần chạy.
- **chunk = 1**: số khối bằng số vị trí, nên có tối đa số lần ghi kết quả và số lần đọc tệp.
- **Mẫu `a` trên chuỗi toàn `a`**: mọi vị trí đều khớp, nên mỗi luồng `push_back` liên tục.

### Kết quả

Chạy 3 lần liên tiếp ngày 27/12/2026 trên mã ở commit 3c66091, GCC 13.2.0, laptop Intel Core i9-10885H
(16 CPU logic, không phải hai máy đo hiệu năng). Cả 3 lần in ra giống nhau:

```
Da chay 2398 lan ham song song (toi da 64 luong, may co 16 CPU logic)
[PASS] test_race_condition: 2401 kiểm tra
```

Trên máy Ultra 7 155H, test này cũng qua ngày 22/12/2026, trước lần sửa mã 25/12
(`results/ultra7-155h/ctest.txt`).

Kết quả đạt yêu cầu khi mọi lần chạy đều in `[PASS] test_race_condition: 2401 kiểm tra`.

## 3. Cài lỗi có chủ đích

Mỗi đột biến sửa **một dòng** trong bản sao của code, build cùng `test_race_condition`
rồi chạy. Code trong repo không bị sửa. Script tự làm toàn bộ các bước:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/run_race_mutants.ps1
```

| # | Đột biến | Loại lỗi | Kết quả mong đợi | Kết quả khi chạy |
|---|---|---|---|---|
| M1 | KMPParallel: mọi luồng `push_back` vào **cùng** `parts[0]` | Data race trên vector | Crash (hỏng bộ nhớ) hoặc FAIL | Crash, mã thoát 0xC0000374 (hỏng heap) |
| M2 | KMPParallel: `schedule(static)` → `schedule(dynamic)` | Sai thứ tự kết quả | FAIL: đủ số vị trí nhưng sai thứ tự | Không xong trong 180 s, bị dừng và tính là phát hiện; chưa quan sát được FAIL do sai thứ tự |
| M3 | KMPStreaming: `buffer` thành `static` (mọi luồng dùng chung) | Data race trên bộ đệm | FAIL: thừa/thiếu vị trí, có thể kèm lỗi đọc | Crash, mã thoát 0xC0000409 |
| M4 | DotProduct: `reduction(+ : sum)` → `shared(sum)` | Lost update | FAIL: tổng lệch so với bản tuần tự | FAIL: 278/2401 kiểm tra sai |

Chạy ngày 27/12/2026 trên cùng laptop i9-10885H: phát hiện 4/4.

Nếu cả 4 đột biến đều bị phát hiện thì test đủ nhạy với các kiểu race có thể xảy ra
trong code này. Chi tiết từng lần chạy nằm ở `build/mutants/mutant*.out.txt` và `*.err.txt`.

## 4. Kết luận

- Phân tích không tìm thấy biến nào bị nhiều luồng ghi mà không có đồng bộ.
- Test stress: chạy 3 lần, mỗi lần 2401 kiểm tra, đều qua.
- Cài lỗi có chủ đích: phát hiện 4/4 đột biến, trong đó M2 được tính do chạy quá 180 s.

Giới hạn: test stress chỉ giảm rủi ro chứ không chứng minh tuyệt đối là không có race.
Một race có thể chỉ lộ ra trên máy hoặc trình biên dịch khác. Phần phân tích ở mục 1
mới là lập luận chính; test và đột biến dùng để kiểm chứng cho lập luận đó.

## 5. Cách chạy

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build.ps1
.\build\test_race_condition.exe
```

`test_race_condition` đã được thêm vào danh sách test trong `CMakeLists.txt`, nên
`scripts/run_tests.ps1` (ctest) cũng chạy test này.

## 6. Công cụ phát hiện race tự động (nếu có Linux/WSL)

ThreadSanitizer phát hiện race ngay khi nó xảy ra, kể cả khi kết quả vẫn đúng. Runtime
OpenMP của GCC (libgomp) không được biên dịch kèm TSan nên dễ báo nhầm. Nên dùng Clang
với runtime LLVM OpenMP (libomp). Từ LLVM 10, runtime này có sẵn công cụ Archer để TSan
hiểu được cách OpenMP đồng bộ.

```bash
clang++ -std=c++17 -O1 -g -fopenmp -fsanitize=thread -Iinclude \
    tests/test_race_condition.cpp src/io/FileReader.cpp src/search/*.cpp \
    src/vector/*.cpp src/utils/NaiveSearch.cpp src/benchmark/Benchmark.cpp \
    -DPTS_DATA_DIR='"data"' -DPTS_BUILD_TYPE='"tsan"' -DPTS_CXX_FLAGS='"tsan"' \
    -o test_race_tsan
TSAN_OPTIONS="ignore_noninstrumented_modules=1" ./test_race_tsan
```

Nhóm chưa chạy cách này (các máy Windows chưa cài WSL). Nên giảm kích thước dữ liệu trong test
khi chạy với TSan, vì TSan làm chương trình chậm đi khoảng 5–15 lần.
