// STUB TẠM THỜI — thay bằng src/search/KMPStreaming.cpp của TV2.
// Không song song thật; đọc tuần tự theo khối có overlap bằng FileRangeReader
// để minh họa cách dùng module I/O. Không dùng số liệu đo từ stub.

#include <stdexcept>

#include "io/FileReader.h"
#include "search/KMPStreaming.h"
#include "utils/NaiveSearch.h"

std::vector<size_t> searchKMPStreaming(const std::string& filename, const std::string& pattern,
                                       int numThreads, size_t chunkSize, SearchTimings*)
{
    if (pattern.empty())
        throw std::invalid_argument("Mẫu tìm kiếm rỗng");
    if (numThreads < 1 || chunkSize < 1)
        throw std::invalid_argument("numThreads và chunkSize phải >= 1");

    FileRangeReader reader(filename);
    const uint64_t n = reader.size();
    const size_t overlap = pattern.size() - 1;
    std::vector<size_t> result;
    std::vector<char> buffer;
    for (uint64_t start = 0; start < n; start += chunkSize)
    {
        // Khối sở hữu các vị trí bắt đầu [start, start + chunkSize).
        reader.readAt(start, chunkSize + overlap, buffer);
        for (size_t local : naiveSearch(buffer, pattern))
            if (local < chunkSize)
                result.push_back(static_cast<size_t>(start) + local);
    }
    return result;
}
