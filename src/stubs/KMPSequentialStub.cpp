// STUB TẠM THỜI — thay bằng src/search/KMPSequential.cpp của TV1.
// Chỉ để benchmark/test của TV3 build được trước. Không dùng số liệu đo từ stub.

#include <stdexcept>

#include "search/KMPSequential.h"
#include "utils/NaiveSearch.h"

std::vector<int> buildLPS(const std::string& pattern)
{
    // Cài đặt O(M^2) đơn giản, chỉ để có giá trị đúng khi chưa có code thật.
    std::vector<int> lps(pattern.size(), 0);
    for (size_t i = 0; i < pattern.size(); ++i)
        for (size_t len = i; len > 0; --len)
            if (pattern.compare(0, len, pattern, i + 1 - len, len) == 0)
            {
                lps[i] = static_cast<int>(len);
                break;
            }
    return lps;
}

std::vector<size_t> searchKMP(const std::vector<char>& text, const std::string& pattern, SearchTimings*)
{
    return naiveSearch(text, pattern);
}
