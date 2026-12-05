#pragma once

// Giao diện đã thống nhất (kế hoạch, mục 8). Người phụ trách cài đặt: TV1.
// Cài đặt thật đặt ở src/search/KMPSequential.cpp. Khi file đó chưa có,
// CMake dùng src/stubs/KMPSequentialStub.cpp (tìm vét cạn) để các phần khác
// vẫn build và test được.
//
// Quy ước chung cho mọi hàm tìm kiếm:
//   - So khớp chính xác theo byte, phân biệt hoa/thường, không chuẩn hóa Unicode.
//   - Trả về vị trí bắt đầu (byte, tính từ 0), TĂNG DẦN, gồm cả khớp chồng lấn
//     (ví dụ "ABA" trong "ABABABA" -> 0, 2, 4).
//   - Mẫu rỗng -> ném std::invalid_argument.
//   - Mẫu dài hơn văn bản hoặc văn bản rỗng -> trả về danh sách rỗng.
//   - `timings` có thể là nullptr; nếu khác nullptr thì nên điền các trường đo được.

#include <cstddef>
#include <string>
#include <vector>

#include "search/SearchTimings.h"

std::vector<int> buildLPS(const std::string& pattern);

std::vector<size_t> searchKMP(
    const std::vector<char>& text,
    const std::string& pattern,
    SearchTimings* timings = nullptr);
