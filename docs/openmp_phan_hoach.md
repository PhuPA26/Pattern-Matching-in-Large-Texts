# Tài liệu kỹ thuật: OpenMP và phân hoạch dữ liệu (TV2)

Tài liệu này mô tả **cách dùng và cách cài đặt** phần song song của TV2 ở mức mã nguồn.
Phần lý do thiết kế (PCAM) và chứng minh tính đúng nằm trong
[bao_cao_TV2_PCAM.md](bao_cao_TV2_PCAM.md). Phần phân tích race condition nằm trong
[race_condition.md](race_condition.md).

## 1. Các tệp và hàm

| Tệp | Hàm | Dùng lại từ repo |
|---|---|---|
| `src/search/KMPParallel.cpp` | `searchKMPParallel(text, pattern, numThreads, chunkSize, timings)` | `buildLPS` (TV1), `kmpScan`, `Timer` |
| `src/search/KMPStreaming.cpp` | `searchKMPStreaming(filename, pattern, numThreads, chunkSize, timings)` | thêm `FileRangeReader`, `getFileSize` (TV3) |
| `src/vector/DotProductParallel.cpp` | `dotProductParallel(A, B)` | — |
| `include/search/KMPCore.h` | `kmpScan(...)`: vòng quét KMP dùng chung, TV2 thêm phần dừng sớm | |

Quy ước chung (theo các header đã thống nhất):
- Mẫu rỗng, `numThreads < 1` hoặc `chunkSize < 1` → `std::invalid_argument`.
- Kết quả là vị trí byte (đếm từ 0), tăng dần, gồm cả khớp chồng lấn, **giống hệt** `searchKMP`.
- `timings` có thể là `nullptr`.
- Tích vô hướng: hai vector khác kích thước → `std::invalid_argument`; vector rỗng → `0.0`;
  số luồng do phía gọi đặt bằng `omp_set_num_threads()`.

Chạy từ dòng lệnh:

```powershell
.\build\pts_search.exe --file data/fixtures/tiny.txt --pattern ABA --mode par --threads 4 --chunk 1M
.\build\pts_search.exe --file data/fixtures/tiny.txt --pattern ABA --mode stream --threads 4 --chunk 1M
.\build\pts_bench_dot.exe --n 10000000 --mode par --threads 4
```

## 2. Phân hoạch dữ liệu

### 2.1 Công thức

```
totalPositions = N - M + 1                     // số vị trí bắt đầu có thể (khi M <= N)
numChunks      = ceil(totalPositions / C)      // K
threads        = min(numThreads, numChunks)

Khối c (0 <= c < K):
  start   = c * C                                           // L
  end     = start + min(C, totalPositions - start)          // R  (sở hữu [L, R))
  scanEnd = min(end + M - 1, N)                             // E  (quét [L, E))
```

- Khối **sở hữu** các vị trí bắt đầu [L, R) và chỉ giữ các lần khớp bắt đầu trong đoạn này.
- Khối **quét** [L, E): thêm tối đa M − 1 byte overlap để thấy trọn các lần khớp bắt đầu gần R.
- `end` được tính bằng `start + min(C, totalPositions - start)` thay vì `min(start + C, ...)`
  để không bị tràn số khi C rất lớn (ví dụ người dùng truyền `--chunk` cực lớn).

### 2.2 Hình minh họa

N = 20, M = 3, C = 5, p = 2:

```
vị trí:  0    5    10   15   20
text:    |....|....|....|....|
khối 0:  [====)--                  sở hữu [0,5),   quét [0,7)    -> luồng 0
khối 1:       [====)--             sở hữu [5,10),  quét [5,12)   -> luồng 0
khối 2:            [====)--        sở hữu [10,15), quét [10,17)  -> luồng 1
khối 3:                 [==)--     sở hữu [15,18), quét [15,20)  -> luồng 1
         ==== phần sở hữu   -- phần overlap (M - 1 = 2 byte)
```

### 2.3 Gọi kmpScan

```cpp
// Bản RAM: quét trực tiếp trên text, vị trí đã là vị trí trong tệp (base = 0)
kmpScan(text.data(), start, scanEnd, /*ownEnd=*/end, /*base=*/0, pattern, lps, local);

// Bản streaming: buffer chứa text[start, scanEnd), vị trí trong buffer + start = vị trí trong tệp
kmpScan(buffer.data(), 0, buffer.size(), /*ownEnd=*/end - start, /*base=*/start, pattern, lps, local);
```

Bên trong `kmpScan`, đầu mỗi vòng lặp có:

```cpp
if (i - j >= ownEnd)   // đoạn đang khớp dở bắt đầu từ ownEnd trở đi
    break;             // mọi lần khớp sau đó thuộc khối sau -> dừng
```

`i - j` là vị trí bắt đầu của đoạn đang khớp dở và chỉ tăng dần. Bản tuần tự truyền
`ownEnd = N` nên không bao giờ vào nhánh này.

### 2.4 Chọn chunkSize

| Tình huống | Gợi ý |
|---|---|
| Kiểm thử tính đúng | C rất nhỏ (1, 2, …, M + 3) để ép mẫu cắt qua ranh giới |
| Bản RAM, chạy đo | C sao cho K ≥ vài lần p; 64 KiB – 4 MiB |
| Bản streaming | C ≥ 64 KiB để mỗi lần đọc tệp đủ lớn; bộ nhớ mỗi luồng ≈ C + M − 1 |
| Tránh | K < p (có luồng không có việc); C = 1 với tệp lớn ở bản streaming (mỗi byte một lần đọc) |

## 3. Các chỉ thị OpenMP đã dùng

### 3.1 KMP trên RAM

```cpp
std::vector<std::vector<size_t>> parts(threads);   // cấp phát trước, không resize trong vùng song song

#pragma omp parallel num_threads(threads)
{
    std::vector<size_t>& local = parts[omp_get_thread_num()];   // kết quả riêng của luồng
    bool ok = true;

#pragma omp for schedule(static)
    for (size_t c = 0; c < numChunks; ++c)
    {
        if (!ok) continue;                   // không được break khỏi omp for
        ...  // tính start, end, scanEnd
        try { kmpScan(..., local); }         // push_back có thể ném std::bad_alloc
        catch (...)
        {
#pragma omp critical(kmp_parallel_error)
            { if (!error) error = std::current_exception(); }
            ok = false;
        }
    }
}   // barrier ngầm: mọi luồng đã xong
if (error) std::rethrow_exception(error);   // ném lại ở luồng chính

// nối parts[0], parts[1], ... theo thứ tự luồng -> tăng dần, không cần sắp xếp
```

- `parallel` + `for` tách riêng (thay vì `parallel for`) để mỗi luồng lấy tham chiếu
  `local` **một lần** trước vòng lặp.
- `schedule(static)` không ghi chunk_size: chuẩn OpenMP quy định chia các vòng lặp thành
  dải liên tiếp, giao theo thứ tự số hiệu luồng. **Đừng đổi sang `dynamic` hay `guided`**:
  thứ tự kết quả sẽ sai (đã kiểm chứng bằng đột biến M2 trong `run_race_mutants.ps1`).
- `num_threads(threads)` với `threads = min(numThreads, numChunks)`: hàm KMP nhận số luồng
  qua tham số, khác với tích vô hướng.
- Biến lặp kiểu `size_t` (không dấu): được hỗ trợ từ OpenMP 3.0.

### 3.2 KMP đọc theo khối

```cpp
#pragma omp parallel num_threads(threads)
{
    std::vector<char> buffer;                // riêng từng luồng, dùng lại giữa các khối
    std::optional<FileRangeReader> reader;   // handle tệp riêng từng luồng
    bool ok = true;
    try { reader.emplace(filename); } catch (const std::exception& e) { recordError(e.what()); ok = false; }

#pragma omp for schedule(static)
    for (uint64_t c = 0; c < numChunks; ++c)
    {
        if (!ok) continue;                   // không được break khỏi omp for
        try { ... reader->readAt(start, want, buffer); ... kmpScan(...); }
        catch (const std::exception& e) { recordError(e.what()); ok = false; }
    }
}
if (failed) throw std::runtime_error(errorMessage);   // ném lại ở luồng chính
```

với

```cpp
auto recordError = [&](const std::string& what) {
#pragma omp critical(kmp_streaming_error)
    { if (!failed) { failed = true; errorMessage = what; } }
};
```

Các quy tắc cần giữ:
- **Exception không được thoát khỏi vùng song song** (OpenMP sẽ gọi `std::terminate`).
  Mọi thứ có thể ném lỗi (mở tệp, đọc tệp, `push_back`) phải nằm trong `try`.
- **Không `break` khỏi `omp for`**: dùng cờ `ok` và `continue`.
- **Không chia sẻ `FileRangeReader`** giữa các luồng (header `FileReader.h` ghi rõ): vị trí
  đọc của một `FILE*` là trạng thái dùng chung.
- `critical` có **tên** (`kmp_streaming_error`) để không chặn nhầm các `critical` không tên
  ở nơi khác trong chương trình.
- `getFileSize` được gọi **trước** vùng song song: nếu tệp không tồn tại thì lỗi được ném
  ngay ở luồng chính.

### 3.3 Tích vô hướng

```cpp
if (A.size() != B.size()) throw std::invalid_argument(...);   // trước vùng song song

double sum = 0.0;
#pragma omp parallel for schedule(static) reduction(+ : sum)
for (long long i = 0; i < n; ++i)
    sum += a[i] * b[i];
```

- `reduction(+ : sum)`: mỗi luồng có bản sao `sum` riêng khởi tạo bằng 0; cuối vòng lặp
  OpenMP cộng các bản sao vào `sum` gốc có đồng bộ.
- **Không** dùng `#pragma omp atomic` hay `critical` cho `sum += ...` trong vòng lặp: đúng
  nhưng mọi phép cộng bị tuần tự hóa, nên còn chậm hơn bản tuần tự.
- **Không** ghi `num_threads`: quy ước trong `DotProduct.h` là lấy số luồng từ
  `omp_set_num_threads()` của phía gọi (benchmark và test đặt trước khi gọi).
- Không dùng `simd` để so sánh tuần tự/song song công bằng: speedup chỉ phản ánh đa luồng,
  không lẫn với vector hóa.

## 4. Đo thời gian (SearchTimings)

| Trường | `searchKMPParallel` | `searchKMPStreaming` |
|---|---|---|
| `preprocess` | Xây bảng LPS | Xây bảng LPS |
| `search` | Thời gian thực của vùng song song | Thời gian thực của vùng song song, **gồm cả đọc tệp** (đọc và quét xen kẽ trong từng luồng) |
| `io` | (không điền) | **Tổng** thời gian đọc của mọi luồng, tính bằng giây-luồng: có thể lớn hơn `search` |
| `merge` | Nối vector kết quả | Nối vector kết quả |

Benchmark ghi các trường này vào các cột `impl_*_s` của CSV.

## 5. Build và kiểm thử

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build.ps1        # CMake tự dùng file thật thay stub
powershell -ExecutionPolicy Bypass -File scripts/run_tests.ps1    # gồm test_race_condition
powershell -ExecutionPolicy Bypass -File scripts/run_race_mutants.ps1
```

Build cần cờ `-fopenmp` (CMake tự thêm qua `find_package(OpenMP)`). Biến môi trường
`OMP_NUM_THREADS` đặt số luồng mặc định cho `pts_search` khi không truyền `--threads`.

## 6. Lỗi thường gặp khi sửa code song song

| Thay đổi | Hậu quả |
|---|---|
| Bỏ overlap (`scanEnd = end`) | Bỏ sót lần khớp vắt qua ranh giới khối |
| Giữ mọi lần khớp tìm thấy trong phần overlap (không lọc `start < end`) | Đếm trùng |
| Đổi `schedule(static)` sang `dynamic` | Kết quả sai thứ tự |
| Mọi luồng `push_back` vào một vector chung | Data race, có thể crash |
| Một `FileRangeReader` hoặc một bộ đệm dùng chung | Data race trên vị trí đọc / dữ liệu |
| Bỏ `reduction`, để `sum` dùng chung | Mất phép cộng (lost update), tổng sai |
| `parts.resize(...)` bên trong vùng song song | Data race trên chính `parts` |
| Ném exception ra khỏi vùng song song | `std::terminate` |
