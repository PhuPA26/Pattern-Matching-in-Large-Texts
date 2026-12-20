# Môi trường thực nghiệm

Thu thập lúc: 2026-12-20 19:56:47 bằng scripts/collect_env.ps1

| Mục | Giá trị |
|---|---|
| CPU | 12th Gen Intel(R) Core(TM) i5-12450HX |
| Số lõi vật lý | 8 |
| Số luồng logic | 12 |
| Xung nhịp tối đa (MHz) | 2400 |
| L2 / L3 cache (KB) | 7168 / 12288 |
| RAM | 11.7 GiB (1 thanh, 4800 MT/s) |
| Hệ điều hành | Microsoft Windows 11 Home Single Language 10.0.26300 (build 26300), 64-bit |
| Ổ đĩa | Micron MTFDKCD512QFM-1BD1AABLA [SSD, NVMe] |
| Chế độ nguồn | Power Scheme GUID: 381b4222-f694-41f0-9685-ff5bb260df2e  (Balanced) |
| Compiler | g++.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r8) 13.2.0 (D:/strawbery/c/bin/g++.exe) |
| CMake | cmake version 3.29.2 |
| Python | Python 3.12.10 |
| matplotlib / numpy | 3.11.1 2.5.2 |

## Thông tin build (pts_bench --build-info)

```text
compiler=GCC 13.2.0
flags=Release | -O3 -DNDEBUG -march=native:ON OpenMP:4.5
openmp=201511
omp_max_threads=12
omp_num_procs=12
impl.KMPSequential=real
impl.KMPParallel=real
impl.KMPStreaming=real
impl.DotProductSequential=real
impl.DotProductParallel=real
```

## Ghi chú cần điền tay khi chạy thực nghiệm

- Máy cắm sạc hay chạy pin; có tắt ứng dụng nặng khác không.
- Lượt chạy là cache nóng (tệp đã nằm trong page cache của Windows) hay đọc lạnh.
- CPU lai (P-core + E-core) nếu có: Windows tự xếp luồng, nên speedup khi vượt số P-core có thể không tuyến tính.
