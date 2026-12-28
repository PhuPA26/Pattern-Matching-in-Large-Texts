# Đóng góp của từng thành viên

Mỗi thành viên commit bằng tài khoản GitHub riêng và chịu trách nhiệm về mục của mình.

## TV1 — Bùi Tiến Đạt, MSSV 202418866 - tài khoản Git `datbui0977`

Vai trò: thuật toán tuần tự, số liệu benchmark trên máy i5-12450HX, slide.

| Sản phẩm | Commit |
|---|---|
| `include/search/KMPCore.h`: vòng quét KMP dùng chung cho bản tuần tự và song song | f161fa2 |
| `src/search/KMPSequential.cpp`: bảng LPS và KMP tuần tự | 87bc4ae |
| `src/vector/DotProductSequential.cpp`: tích vô hướng tuần tự | a283383 |
| `src/search/KMPParallel.cpp`: sửa tràn số khi tính số khối với `chunkSize` lớn | e48e4e8 |
| `results/environment.md`, biểu đồ benchmark trên i5-12450HX | 9218c14, 2893b3c, d721b2a |
| Slide: `slide-chu-de-7-ban-sua/` | 9393f47, ddfa1b5, 5a5b0c2, 9ef497d |

## TV2 — Phạm Anh Phú, MSSV 202418960 - tài khoản Git `PhuPA26`

Vai trò: thuật toán song song với OpenMP, thiết kế PCAM, kiểm tra race condition, báo cáo.

| Sản phẩm | Commit |
|---|---|
| `src/search/KMPParallel.cpp`: KMP song song trên RAM; `src/search/KMPStreaming.cpp`: KMP song song đọc theo khối; dừng sớm trong `include/search/KMPCore.h` | 5fc74ea |
| `src/vector/DotProductParallel.cpp`: tích vô hướng song song | 0c0069f |
| `tests/test_race_condition.cpp`, `scripts/run_race_mutants.ps1` | 9142e34 |
| `docs/bao_cao_TV2_PCAM.md`, `docs/openmp_phan_hoach.md`, `docs/race_condition.md` | 9142e34 |
| Xử lý ngoại lệ trong `searchKMPParallel`, kiểm tra tham số `--chunk`, bổ sung test | a5ec1d8 |
| Sửa slide, bổ sung test với C = 6 và 3 luồng; xuất lại PDF slide | ab624ea, 3745027 |
| Báo cáo LaTeX: `docs/bao-cao/` | a823fce, 3c66091 |

## TV3 — Trần Văn Quyết, MSSV 202418976 — tài khoản Git `tranvanquyet-06`

Vai trò: I/O, dữ liệu, kiểm thử, benchmark, tích hợp, thực nghiệm.

| Sản phẩm | Commit |
|---|---|
| Dữ liệu: `scripts/download_datasets.py`, `prepare_benchmarks.py`, `verify_datasets.py`, manifest, mẫu, đáp án đối chiếu | 7cfecdb |
| `CMakeLists.txt`, giao diện các module trong `include/` (theo mục 8 kế hoạch), stub tạm | bdcaef1 |
| `include/io/FileReader.h`, `src/io/FileReader.cpp`: đọc toàn bộ, đọc theo vùng (offset 64-bit), tên tệp Unicode | 11dea7b |
| `tests/test_file_reader.cpp`, `tests/TestUtil.h` | 11dea7b |
| `tests/test_search_correctness.cpp`, `tests/test_dot_product.cpp`, `src/utils/NaiveSearch.cpp` | f18c110 |
| `src/benchmark/*`, `include/benchmark/*`: đo nhiều lượt, đối chiếu đáp án, ghi CSV, bộ nhớ đỉnh | 6aad83d |
| `src/utils/DataGenerator.cpp`, `src/main.cpp` | 6aad83d |
| `scripts/build.ps1`, `run_tests.ps1`, `generate_data.ps1`, `run_benchmark.ps1`, `run_dot_benchmark.ps1`, `collect_env.ps1`, `plot_results.py` | d296268 |
| Giữ nguyên byte CRLF của dữ liệu kiểm thử | d5c268f |
| Tích hợp: build chạy đúng với mọi PATH (chép DLL runtime đúng compiler), phát hiện bộ GCC 12.1 có libgomp lỗi | 8ce0f74 |
| Thực nghiệm: `results/raw/*.csv`, `results/summary_*.csv`, `results/charts/*.png`, `results/environment.md` | 8ce0f74 |
| `docs/bao_cao_TV3_thuc_nghiem.md`, `scripts/fill_slide_numbers.py`, số liệu và biểu đồ trên slide | 8ce0f74, bf4a38a, 6c7bd43, dd5a310, 5320600 |
