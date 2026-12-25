// =============================================================================
// KMPStreaming.cpp - KMP SONG SONG đọc tệp THEO KHỐI, không nạp cả tệp (TV2).
// Cài đặt hàm đã khai báo trong include/search/KMPStreaming.h:
//   std::vector<size_t> searchKMPStreaming(const std::string& filename,
//                                          const std::string& pattern,
//                                          int numThreads, size_t chunkSize,
//                                          SearchTimings* timings = nullptr);
// Khi file này tồn tại, CMake tự dùng nó thay cho src/stubs/KMPStreamingStub.cpp.
//
// Dùng lại phần đã có trong repo:
//   - FileRangeReader, getFileSize (io/FileReader.h, TV3): đọc theo vùng ở chế độ
//     binary, offset 64-bit (tệp > 2 GB), mở được tên tệp tiếng Việt, báo lỗi bằng exception
//   - buildLPS (TV1), kmpScan (KMPCore.h), Timer (TV3)
// =============================================================================

#include "search/KMPStreaming.h"

#include <omp.h>

#include <algorithm>  // std::min
#include <cstdint>    // uint64_t
#include <exception>
#include <optional>
#include <stdexcept>  // std::invalid_argument, std::runtime_error

#include "benchmark/Timer.h"
#include "io/FileReader.h"
#include "search/KMPCore.h"
#include "search/KMPSequential.h"  // buildLPS

// -----------------------------------------------------------------------------
// Chia khối giống hệt searchKMPParallel: khối c sở hữu vị trí bắt đầu [start, end),
// start = c * chunkSize. Mỗi luồng:
//   - mở tệp bằng FileRangeReader RIÊNG (không chia sẻ handle giữa các luồng),
//   - với mỗi khối của mình, đọc [start, min(N, end + M - 1)) vào bộ đệm riêng
//     (tái sử dụng giữa các khối) -> RAM mỗi luồng ~ chunkSize + M - 1,
//   - chạy kmpScan trên bộ đệm; base = start đổi vị trí trong bộ đệm thành vị trí trong tệp.
// Exception không được thoát khỏi vùng song song OpenMP, nên mỗi luồng tự bắt lỗi,
// ghi lại lỗi đầu tiên, và ném lại sau khi vùng song song kết thúc.
// -----------------------------------------------------------------------------
std::vector<size_t> searchKMPStreaming(const std::string& filename, const std::string& pattern,
                                       int numThreads, size_t chunkSize, SearchTimings* timings)
{
    if (pattern.empty())
        throw std::invalid_argument("Mẫu tìm kiếm rỗng");
    if (numThreads < 1 || chunkSize < 1)
        throw std::invalid_argument("numThreads và chunkSize phải >= 1");

    const uint64_t n = getFileSize(filename);  // chỉ lấy kích thước, không đọc dữ liệu
    const size_t m = pattern.size();
    std::vector<size_t> result;
    if (m > n)
        return result;

    Timer t;
    const std::vector<int> lps = buildLPS(pattern);
    if (timings != nullptr)
        timings->preprocess = t.elapsed();

    t.reset();
    const uint64_t totalPositions = n - m + 1;
    // Chia làm tròn lên. Không dùng (totalPositions + chunkSize - 1) / chunkSize vì tràn số khi chunkSize rất lớn.
    const uint64_t numChunks = totalPositions / chunkSize + (totalPositions % chunkSize != 0 ? 1 : 0);
    const int threads = static_cast<int>(std::min<uint64_t>(static_cast<uint64_t>(numThreads), numChunks));
    std::vector<std::vector<size_t>> parts(static_cast<size_t>(threads));
    std::vector<double> ioSeconds(static_cast<size_t>(threads), 0.0);  // thời gian đọc của từng luồng

    bool failed = false;
    std::string errorMessage;
    auto recordError = [&](const std::string& what) {
#pragma omp critical(kmp_streaming_error)
        {
            if (!failed)
            {
                failed = true;
                errorMessage = what;
            }
        }
    };

#pragma omp parallel num_threads(threads)
    {
        const size_t tid = static_cast<size_t>(omp_get_thread_num());
        std::vector<size_t>& local = parts[tid];
        std::vector<char> buffer;               // bộ đệm riêng, dùng lại cho mọi khối của luồng
        std::optional<FileRangeReader> reader;  // handle tệp riêng của luồng
        bool ok = true;
        try
        {
            reader.emplace(filename);
        }
        catch (const std::exception& e)
        {
            recordError(e.what());
            ok = false;
        }

#pragma omp for schedule(static)
        for (uint64_t c = 0; c < numChunks; ++c)
        {
            if (!ok)
                continue;  // không break được khỏi omp for; bỏ qua các khối còn lại
            try
            {
                const uint64_t start = c * chunkSize;
                const uint64_t end = start + std::min<uint64_t>(chunkSize, totalPositions - start);
                const uint64_t readEnd = std::min<uint64_t>(end + m - 1, n);  // cộng overlap M - 1
                const size_t want = static_cast<size_t>(readEnd - start);

                Timer io;
                reader->readAt(start, want, buffer);
                ioSeconds[tid] += io.elapsed();
                if (buffer.size() != want)
                    throw std::runtime_error("Đọc thiếu byte (tệp bị thay đổi trong khi đọc): '" + filename + "'");

                // Quét toàn bộ bộ đệm, chỉ giữ khớp bắt đầu < end (tính trong bộ đệm: end - start)
                kmpScan(buffer.data(), 0, buffer.size(), static_cast<size_t>(end - start),
                        static_cast<size_t>(start), pattern, lps, local);
            }
            catch (const std::exception& e)
            {
                recordError(e.what());
                ok = false;
            }
        }
    }
    if (failed)
        throw std::runtime_error(errorMessage);
    if (timings != nullptr)
    {
        // search: thời gian thực của cả vùng song song (gồm cả đọc tệp, vì đọc và quét đan xen).
        // io: TỔNG thời gian đọc của mọi luồng (giây-luồng), như ghi chú trong KMPStreaming.h.
        timings->search = t.elapsed();
        double io = 0.0;
        for (double s : ioSeconds)
            io += s;
        timings->io = io;
    }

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
