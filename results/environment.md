# Môi trường thực nghiệm

Thu thập lúc: 2026-12-16 23:41:40 bằng scripts/collect_env.ps1

| Mục | Giá trị |
|---|---|
| CPU | Intel(R) Core(TM) i9-10885H CPU @ 2.40GHz |
| Số lõi vật lý | 8 |
| Số luồng logic | 16 |
| Xung nhịp tối đa (MHz) | 2400 |
| L2 / L3 cache (KB) | 2048 / 16384 |
| RAM | 31.7 GiB (2 thanh, 2933 MT/s) |
| Hệ điều hành | Microsoft Windows 11 Pro 10.0.26300 (build 26300), 64-bit |
| Ổ đĩa | SAMSUNG MZVLB1T0HBLR-00000 [SSD, NVMe] |
| Chế độ nguồn | Power Scheme GUID: 381b4222-f694-41f0-9685-ff5bb260df2e  (Balanced) |
| Compiler | g++.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r8) 13.2.0 |
| CMake | cmake version 3.29.2 |
| Python | Python 3.13.12 |
| matplotlib / numpy | 3.11.2 2.4.4 |

## Thông tin build (pts_bench --build-info)

```text
compiler=GCC 13.2.0
flags=Release | -O3 -DNDEBUG -march=native:ON OpenMP:4.5
openmp=201511
omp_max_threads=16
omp_num_procs=16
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
