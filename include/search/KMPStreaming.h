#pragma once

// Giao diện đã thống nhất (kế hoạch, mục 8). Người phụ trách cài đặt: TV2.
// Cài đặt thật: src/search/KMPStreaming.cpp (khi chưa có, CMake dùng stub).
// Đọc tệp bằng FileRangeReader / readFileRange trong io/FileReader.h (TV3).
//
// Quy ước: như KMPParallel.h. Không được đọc toàn bộ tệp vào RAM một lần;
// mỗi luồng chỉ giữ bộ đệm cỡ chunkSize + (độ dài mẫu - 1).
// Nếu điền `timings->io`, đó là tổng thời gian đọc của mọi luồng (giây-luồng),
// nên ghi chú điều này khi phân tích.

#include <cstddef>
#include <string>
#include <vector>

#include "search/SearchTimings.h"

std::vector<size_t> searchKMPStreaming(
    const std::string& filename,
    const std::string& pattern,
    int numThreads,
    size_t chunkSize,
    SearchTimings* timings = nullptr);
