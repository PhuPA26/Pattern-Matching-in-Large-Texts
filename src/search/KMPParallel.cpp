// =============================================================================
// KMPParallel.cpp - KMP SONG SONG trên RAM bằng OpenMP (TV2).
// Cài đặt hàm đã khai báo trong include/search/KMPParallel.h:
//   std::vector<size_t> searchKMPParallel(const std::vector<char>& text,
//                                         const std::string& pattern,
//                                         int numThreads, size_t chunkSize,
//                                         SearchTimings* timings = nullptr);
// Khi file này tồn tại, CMake tự dùng nó thay cho src/stubs/KMPParallelStub.cpp.
//
// Dùng lại phần đã có trong repo:
//   - buildLPS (KMPSequential.cpp, TV1)  : bảng LPS
//   - kmpScan  (KMPCore.h)               : vòng quét KMP, có dừng sớm ở ranh giới khối
//   - Timer    (benchmark/Timer.h, TV3)  : đo thời gian
// Văn bản đã được nạp vào RAM bằng readAllFile (io/FileReader.h, TV3) ở phía gọi.
// =============================================================================

#include "search/KMPParallel.h"
#include <utility>
#include <omp.h>

#include <algorithm>  // std::min
#include <exception>  // std::exception_ptr
#include <stdexcept>  // std::invalid_argument

#include "benchmark/Timer.h"
#include "search/KMPCore.h"
#include "search/KMPSequential.h"  // buildLPS

// -----------------------------------------------------------------------------
// Chia việc theo VỊ TRÍ BẮT ĐẦU khớp [0, totalPositions), totalPositions = N - M + 1.
// Khối c sở hữu các vị trí bắt đầu [start, end) với start = c * chunkSize.
// Mỗi khối quét thêm tối đa M - 1 byte sau end (overlap) để bắt lần khớp nằm vắt
// qua ranh giới; kmpScan chỉ giữ khớp bắt đầu < end và dừng sớm khi đoạn đang
// khớp dở đã bắt đầu từ end trở đi, nên mỗi lần khớp được đếm đúng một lần.
// Đúng với mọi chunkSize >= 1, kể cả chunkSize < M.
//
// Thứ tự kết quả: schedule(static) không ghi chunk_size giao cho mỗi luồng một
// dải khối LIÊN TIẾP, theo thứ tự số hiệu luồng. Mỗi luồng ghi vào vector riêng,
// nối các vector theo thứ tự luồng là được dãy tăng dần, không cần sắp xếp.
//
// Exception (ví dụ hết RAM khi push_back) không được thoát khỏi vùng song song OpenMP:
// mỗi luồng tự bắt, giữ lại lỗi đầu tiên, và ném lại sau khi vùng song song kết thúc.
// -----------------------------------------------------------------------------
std::vector<size_t> searchKMPParallel(const std::vector<char>& text, const std::string& pattern,
                                      int numThreads, size_t chunkSize, SearchTimings* timings)
{
    if (pattern.empty())
        throw std::invalid_argument("Mẫu tìm kiếm rỗng");
    if (numThreads < 1 || chunkSize < 1)
        throw std::invalid_argument("numThreads và chunkSize phải >= 1");

    std::vector<size_t> result;
    const size_t n = text.size();     // độ dài văn bản
    const size_t m = pattern.size();  // độ dài mẫu
    if (m > n)                        // mẫu dài hơn văn bản -> không thể khớp
        return result;

    Timer t;
    const std::vector<int> lps = buildLPS(pattern);  // O(M), dùng chung cho mọi luồng (chỉ đọc)
    if (timings != nullptr)
        timings->preprocess = t.elapsed();

    t.reset();
    const size_t totalPositions = n - m + 1;                             // số vị trí bắt đầu có thể
    const size_t numChunks = totalPositions / chunkSize + (totalPositions % chunkSize != 0 ? 1 : 0);  // chia làm tròn lên
    // Không tạo nhiều luồng hơn số khối
    const int threads = static_cast<int>(std::min<size_t>(static_cast<size_t>(numThreads), numChunks));
    std::vector<std::vector<size_t>> parts(static_cast<size_t>(threads));  // kết quả riêng của từng luồng

    std::exception_ptr error;  // lỗi đầu tiên gặp trong vùng song song (nullptr = không có lỗi)

#pragma omp parallel num_threads(threads)
    {
        std::vector<size_t>& local = parts[static_cast<size_t>(omp_get_thread_num())];
        bool ok = true;

#pragma omp for schedule(static)
        for (size_t c = 0; c < numChunks; ++c)
        {
            if (!ok)
                continue;  // không break được khỏi omp for; bỏ qua các khối còn lại
            const size_t start = c * chunkSize;                                   // vị trí bắt đầu đầu tiên của khối
            const size_t end = start + std::min(chunkSize, totalPositions - start);  // không tính end
            const size_t scanEnd = std::min(end + m - 1, n);                      // cộng phần overlap M - 1
            try
            {
                kmpScan(text.data(), start, scanEnd, end, 0, pattern, lps, local);
            }
            catch (...)
            {
#pragma omp critical(kmp_parallel_error)
                {
                    if (!error)
                        error = std::current_exception();
                }
                ok = false;
            }
        }
    }
    if (error)
        std::rethrow_exception(error);
    if (timings != nullptr)
        timings->search = t.elapsed();

    t.reset();
    size_t total = 0;
    for (const auto& p : parts)
        total += p.size();
    result.reserve(total);
    for (const auto& p : parts)  // nối theo thứ tự luồng -> tăng dần
        result.insert(result.end(), p.begin(), p.end());
    if (timings != nullptr)
        timings->merge = t.elapsed();

    return result;
}
