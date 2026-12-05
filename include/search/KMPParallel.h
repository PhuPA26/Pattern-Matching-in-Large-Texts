#pragma once

// Giao diện đã thống nhất (kế hoạch, mục 8). Người phụ trách cài đặt: TV2.
// Cài đặt thật: src/search/KMPParallel.cpp (khi chưa có, CMake dùng stub).
//
// Quy ước: như KMPSequential.h, cộng thêm:
//   - numThreads >= 1, chunkSize >= 1; vi phạm -> std::invalid_argument.
//   - Phải đúng với MỌI chunkSize >= 1, kể cả chunkSize < độ dài mẫu
//     (khối sở hữu [L, R), tìm trên [L, min(N, R + M - 1)), chỉ giữ khớp bắt đầu < R).
//   - Kết quả phải giống hệt searchKMP (cùng thứ tự tăng dần).

#include <cstddef>
#include <string>
#include <vector>

#include "search/SearchTimings.h"

std::vector<size_t> searchKMPParallel(
    const std::vector<char>& text,
    const std::string& pattern,
    int numThreads,
    size_t chunkSize,
    SearchTimings* timings = nullptr);
