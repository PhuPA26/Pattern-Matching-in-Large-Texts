# Tìm kiếm mẫu song song trong văn bản lớn — Chủ đề 7

Đồ án môn **Lập trình tính toán song song**. Tìm tất cả vị trí xuất hiện của một hoặc
nhiều mẫu trong tệp lớn bằng KMP: bản tuần tự, bản song song OpenMP trên RAM và bản
song song đọc theo khối. Kèm bài chung A1: tích vô hướng hai vector.

> Trạng thái: khung project, module đọc tệp, kiểm thử, benchmark và script đã xong (TV3).
> KMP và tích vô hướng đang là **stub** cho tới khi TV1/TV2 thêm code thật — xem mục 4.

## 1. Yêu cầu

- Windows 10/11, **g++ ≥ 9 có OpenMP** (đã thử MinGW-w64 GCC 12.1), CMake ≥ 3.20, Ninja hoặc MinGW Make.
- Python 3.10+ với `numpy`, `matplotlib` (chỉ để vẽ biểu đồ).
- Dữ liệu trong `data/` — cách tải và kiểm chứng xem [data/README.md](data/README.md).

## 2. Build và kiểm thử

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build.ps1
powershell -ExecutionPolicy Bypass -File scripts/run_tests.ps1
```

`build.ps1` luôn chạy lại bước configure để CMake nhận file mới trong `src/search/`,
`src/vector/`, rồi in `pts_bench --build-info` (compiler, cờ tối ưu, phần nào còn là stub).

Các bài kiểm thử:

| Test | Nội dung |
|---|---|
| `test_file_reader` | Đọc toàn bộ / theo vùng, cắt ở cuối tệp, giữ nguyên CRLF và byte 0, nhiều luồng đọc song song, tên tệp tiếng Việt, đọc mẫu hex và đáp án `.u64` |
| `test_search_correctness` | 3 phiên bản KMP so với: ca viết tay, `data/fixtures/cases.json`, 600 chuỗi ngẫu nhiên × chunkSize 1..M+3 × 1–8 luồng (ép mẫu cắt qua ranh giới khối), đối chiếu với tìm vét cạn |
| `test_dot_product` | Kết quả chính xác với số nguyên, sai số tương đối ≤ 1e-9 với số thực, 1–12 luồng, lỗi khác kích thước |

## 3. Chạy chương trình

```powershell
# Tìm một mẫu
.\build\pts_search.exe --file data/fixtures/tiny.txt --pattern ABA
.\build\pts_search.exe --file data/corpora/english.200MB.txt --pattern-hex 2074686520 --mode par --threads 8 --chunk 1M

# Đo một cấu hình (ghi CSV)
.\build\pts_bench.exe --file data/corpora/english.200MB.txt --dataset english200 `
    --patterns-file data/patterns/english200.hex.txt --num-patterns 10 `
    --truth-dir data/ground_truth/positions/english200 `
    --mode par --threads 4 --chunk 1M --repeat 5 --warmup 1 --csv results/raw/test.csv
```

## 4. Cấu trúc và phân công

```text
include/             giao diện đã thống nhất (kế hoạch mục 8)
  search/            KMPSequential.h (TV1), KMPParallel.h, KMPStreaming.h (TV2), SearchTimings.h
  vector/            DotProduct.h (TV1 tuần tự, TV2 song song)
  io/FileReader.h    TV3
  benchmark/         Timer.h, Benchmark.h (TV3)
  utils/NaiveSearch.h  tìm vét cạn — chỉ làm đáp án đối chiếu
src/
  search/            ← TV1/TV2 thêm KMPSequential.cpp, KMPParallel.cpp, KMPStreaming.cpp
  vector/            ← TV1/TV2 thêm DotProductSequential.cpp, DotProductParallel.cpp
  stubs/             bản tạm (vét cạn, không song song) — tự bị thay khi có file thật
  io/  benchmark/  utils/  main.cpp     TV3
tests/               kiểm thử (TV3)
scripts/             build, test, sinh dữ liệu, benchmark, môi trường, vẽ biểu đồ (TV3)
data/                corpus, mẫu, đáp án (xem data/README.md); data/generated/ không commit
results/raw/         CSV thô của các lần chạy thật; results/charts/ biểu đồ
docs/                báo cáo, slide
```

**Cách thay stub bằng code thật:** tạo đúng tên file trong `src/search/` hoặc
`src/vector/` và cài đặt đúng chữ ký trong header tương ứng. Chạy lại `build.ps1`. CMake sẽ
dùng file thật thay stub; `pts_bench --build-info` sẽ chuyển sang `real`.

Quy ước trong header (đã thống nhất):
- So khớp theo byte, vị trí tính từ 0, trả về tăng dần, có cả khớp chồng lấn.
- Mẫu rỗng, `numThreads < 1` hoặc `chunkSize < 1` → `std::invalid_argument`.
- Bản song song phải đúng với **mọi** `chunkSize ≥ 1`, kể cả khi nhỏ hơn độ dài mẫu.
- Tham số cuối `SearchTimings* timings = nullptr` là tùy chọn. Nếu điền thì CSV có thêm
  thời gian tiền xử lý (LPS) và gộp kết quả.

## 5. Thực nghiệm

```powershell
# 1. Ghi môi trường máy (CPU, lõi, RAM, OS, compiler, cờ) -> results/environment.md
powershell -ExecutionPolicy Bypass -File scripts/collect_env.ps1

# 2. (Tùy chọn) tạo trước bản cắt đầu corpus nhiều kích thước -> data/generated/
powershell -ExecutionPolicy Bypass -File scripts/generate_data.ps1 -Datasets english200,dna200 -Sizes 1M,10M,50M,100M

# 3. Chạy thử nhanh pipeline (ghi vào build/, không phải số liệu báo cáo)
powershell -ExecutionPolicy Bypass -File scripts/run_benchmark.ps1 -Quick

# 4. Chạy thật (từ chối chạy nếu còn stub)
powershell -ExecutionPolicy Bypass -File scripts/run_benchmark.ps1 -Datasets english200,dna200 `
    -Sizes 1M,10M,50M,full -Threads 1,2,4,8 -Chunks 64K,1M,4M -NumPatterns 1,10 -Repeat 5 -Warmup 1
powershell -ExecutionPolicy Bypass -File scripts/run_dot_benchmark.ps1 -Sizes 1000000,10000000,50000000 -Threads 1,2,4,8

# 5. Tổng hợp và vẽ biểu đồ -> results/summary_*.csv, results/charts/*.png
python scripts/plot_results.py
```

Phương pháp đo:
- Mỗi cấu hình chạy trong **một tiến trình riêng**: 1 lượt khởi động (bị loại khi thống kê) và 5 lượt đo.
- Thống kê theo yêu cầu đề: median, min, max, Q1/Q3, IQR, độ lệch chuẩn.
- Các phạm vi thời gian:
  - `io_s`: đọc tệp.
  - `search_s`: phần tìm kiếm.
  - `total_s`: tổng hai phần trên.
  - Các cột `impl_*_s`: do code của TV1/TV2 tự báo cáo, nếu có.
- Speedup chỉ tính khi hai bên cùng phạm vi đo: `total_s` so với `total_s`, `search_s` so với `search_s`.
  - `speedup = median(T_tuần tự) / median(T_song song)`.
  - `efficiency = speedup / số luồng`.
- Lượt đầu mỗi cấu hình được **đối chiếu với đáp án** `data/ground_truth/positions/` (15 mẫu
  đầu mỗi corpus có đáp án). Các lượt sau được so bằng hash với lượt đầu.
  - Kết quả sai: chương trình dừng với mã 2.
  - `plot_results.py` cảnh báo khi gặp dòng sai.
- Số liệu từ stub bị `run_benchmark.ps1` từ chối và bị `plot_results.py` loại ra, trừ khi thêm
  `-AllowStub` / `--allow-stub` để thử pipeline. Khi đó biểu đồ có chữ "STUB" in chìm.
- Các lượt lặp lại đọc tệp từ page cache của Windows (cache nóng). Báo cáo phải ghi rõ
  điều này, không gọi đó là phép đo đọc đĩa lạnh.
- CPU lai P-core/E-core (ví dụ i5-12450HX: 4P + 4E, 12 luồng): speedup khi vượt 4 luồng
  sẽ không tuyến tính. Đây là điểm cần phân tích trong báo cáo.

## 6. Tài liệu nộp kèm

- [AI_USAGE.md](AI_USAGE.md): khai báo sử dụng AI.
- `CONTRIBUTIONS.md`: đóng góp từng thành viên.
- `docs/`: báo cáo và slide.
- Nguồn và giấy phép dữ liệu: [data/SOURCES.md](data/SOURCES.md).
