# Môi trường thực nghiệm

Thu thập lúc: 2026-12-22 00:45:43 bằng scripts/collect_env.ps1

| Mục | Giá trị |
|---|---|
| CPU | Intel(R) Core(TM) Ultra 7 155H |
| Số lõi vật lý | 16 |
| Số luồng logic | 22 |
| Xung nhịp tối đa (MHz) | 1400 |
| L2 / L3 cache (KB) | 18432 / 24576 |
| RAM | 31.7 GiB (2 thanh, 7467 MT/s) |
| Hệ điều hành | Microsoft Windows 11 Home Single Language 10.0.26300 (build 26300), 64-bit |
| Ổ đĩa | SAMSUNG MZAL81T0HDLB-00BL2 [SSD, NVMe] |
| Chế độ nguồn | Power Scheme GUID: 381b4222-f694-41f0-9685-ff5bb260df2e  (Balanced) |
| Compiler | g++.exe (Rev5, Built by MSYS2 project) 15.1.0 (C:/msys64/ucrt64/bin/g++.exe) |
| CMake | cmake version 4.5.1 |
| Python | Python 3.11.9 |
| matplotlib / numpy | 3.10.3 2.3.1 |

## Thông tin build (pts_bench --build-info)

```text
compiler=GCC 15.1.0
flags=Release | -O3 -DNDEBUG -march=native:ON OpenMP:4.5
openmp=201511
omp_max_threads=22
omp_num_procs=22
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
