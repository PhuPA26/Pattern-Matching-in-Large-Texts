#pragma once

// Bài chung A1 — giao diện đã thống nhất (kế hoạch, mục 8).
// TV1: src/vector/DotProductSequential.cpp, TV2: src/vector/DotProductParallel.cpp.
// Khi chưa có, CMake dùng stub trong src/stubs/.
//
// Quy ước:
//   - A.size() != B.size() -> std::invalid_argument.
//   - Vector rỗng -> 0.0.
//   - Bản song song dùng số luồng do omp_set_num_threads() đặt trước khi gọi.

#include <vector>

double dotProductSequential(const std::vector<double>& A, const std::vector<double>& B);

double dotProductParallel(const std::vector<double>& A, const std::vector<double>& B);
