// STUB TẠM THỜI — thay bằng src/search/KMPParallel.cpp của TV2.
// Không song song thật; chỉ để benchmark/test của TV3 build được trước.

#include <stdexcept>

#include "search/KMPParallel.h"
#include "utils/NaiveSearch.h"

std::vector<size_t> searchKMPParallel(const std::vector<char>& text, const std::string& pattern,
                                      int numThreads, size_t chunkSize, SearchTimings*)
{
    if (numThreads < 1 || chunkSize < 1)
        throw std::invalid_argument("numThreads và chunkSize phải >= 1");
    return naiveSearch(text, pattern);
}
