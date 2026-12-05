#include "utils/NaiveSearch.h"

#include <cstring>
#include <stdexcept>

std::vector<size_t> naiveSearch(const char* text, size_t n, const std::string& pattern)
{
    if (pattern.empty())
        throw std::invalid_argument("Mẫu tìm kiếm rỗng");
    std::vector<size_t> result;
    const size_t m = pattern.size();
    if (m > n)
        return result;
    for (size_t i = 0; i + m <= n; ++i)
    {
        if (text[i] == pattern[0] && std::memcmp(text + i, pattern.data(), m) == 0)
            result.push_back(i);
    }
    return result;
}
