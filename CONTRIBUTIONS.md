# Đóng góp của từng thành viên

Mỗi thành viên commit bằng tài khoản GitHub riêng và tự viết mục của mình.

## TV1 — (TV1 tự điền)

## TV2 — (TV2 tự điền)

## TV3 — Trần Văn Quyết, MSSV 202418976 — tài khoản Git `tranvanquyet-06`

Vai trò: I/O, dữ liệu, kiểm thử, benchmark, tích hợp, thực nghiệm.

| Sản phẩm | Commit |
|---|---|
| Dữ liệu: `scripts/download_datasets.py`, `prepare_benchmarks.py`, `verify_datasets.py`, manifest, mẫu, đáp án đối chiếu | 7cfecdb |
| `CMakeLists.txt`, giao diện các module trong `include/` (theo mục 8 kế hoạch), stub tạm | bdcaef1 |
| `include/io/FileReader.h`, `src/io/FileReader.cpp`: đọc toàn bộ, đọc theo vùng (offset 64-bit), tên tệp Unicode | 11dea7b |
| `tests/test_file_reader.cpp`, `tests/test_search_correctness.cpp`, `tests/test_dot_product.cpp`, `tests/TestUtil.h` | f18c110 |
| `src/benchmark/*`, `include/benchmark/*`: đo nhiều lượt, đối chiếu đáp án, ghi CSV, bộ nhớ đỉnh | 6aad83d |
| `src/utils/DataGenerator.cpp`, `src/utils/NaiveSearch.cpp`, `src/main.cpp` | 6aad83d |
| `scripts/build.ps1`, `run_tests.ps1`, `generate_data.ps1`, `run_benchmark.ps1`, `run_dot_benchmark.ps1`, `collect_env.ps1`, `plot_results.py` | d296268 |
| Giữ nguyên byte CRLF của dữ liệu kiểm thử | d5c268f |
| Tích hợp: build chạy đúng với mọi PATH (chép DLL runtime đúng compiler), phát hiện bộ GCC 12.1 có libgomp lỗi | 8ce0f74 |
| Thực nghiệm: `results/raw/*.csv`, `results/summary_*.csv`, `results/charts/*.png`, `results/environment.md` | 8ce0f74 |
| `docs/bao_cao_TV3_thuc_nghiem.md`, `scripts/fill_slide_numbers.py`, số liệu và biểu đồ trên slide | 8ce0f74, bf4a38a, 6c7bd43 |
