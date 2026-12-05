#pragma once

// Tìm kiếm vét cạn O(N*M) — TV3.
// CHỈ dùng làm bộ đối chiếu (oracle) trong kiểm thử và trong stub tạm thời,
// không phải thuật toán của đồ án. Theo cùng quy ước với searchKMP.

#include <cstddef>
#include <string>
#include <vector>

std::vector<size_t> naiveSearch(const char* text, size_t n, const std::string& pattern);

inline std::vector<size_t> naiveSearch(const std::vector<char>& text, const std::string& pattern)
{
    return naiveSearch(text.data(), text.size(), pattern);
}
