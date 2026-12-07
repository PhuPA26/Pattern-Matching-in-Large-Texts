// =============================================================================
// KMPSequential.cpp - KMP TUẦN TỰ (TV1).
// Cài đặt 2 hàm đã khai báo trong include/search/KMPSequential.h:
//   std::vector<int>    buildLPS(const std::string& pattern);
//   std::vector<size_t> searchKMP(const std::vector<char>& text,
//                                 const std::string& pattern,
//                                 SearchTimings* timings = nullptr);
// Khi file này tồn tại, CMake tự dùng nó thay cho src/stubs/KMPSequentialStub.cpp.
// =============================================================================

#include "search/KMPSequential.h"   // khai báo buildLPS, searchKMP (đã có sẵn trong repo)

#include <stdexcept>                // std::invalid_argument

#include "benchmark/Timer.h"        // Timer: đo thời gian (TV3 đã viết)
#include "search/KMPCore.h"         // kmpScan: vòng quét KMP dùng chung

// -----------------------------------------------------------------------------
// buildLPS: tính bảng LPS (Longest Proper Prefix which is also Suffix).
// lps[i] = độ dài tiền tố thực sự dài nhất của pattern[0..i] đồng thời là hậu tố
// của pattern[0..i]. Ví dụ "ABABC" -> [0, 0, 1, 2, 0]. Độ phức tạp O(M).
// -----------------------------------------------------------------------------
std::vector<int> buildLPS(const std::string& pattern)
{
    const int m = static_cast<int>(pattern.size());  // độ dài mẫu
    std::vector<int> lps(m, 0);                      // khởi tạo toàn 0; lps[0] luôn = 0
    int len = 0;                                     // độ dài tiền tố = hậu tố của pattern[0..i-1]
    for (int i = 1; i < m; ++i)                      // tính lần lượt lps[1], lps[2], ..., lps[m-1]
    {
        // Không kéo dài được: lùi len về tiền tố ngắn hơn (dùng chính các lps đã tính)
        while (len > 0 && pattern[i] != pattern[len])
            len = lps[len - 1];
        if (pattern[i] == pattern[len])              // ký tự khớp -> tiền tố = hậu tố dài thêm 1
            ++len;
        lps[i] = len;                                // ghi kết quả cho vị trí i
    }
    return lps;
}

// -----------------------------------------------------------------------------
// searchKMP: tìm tất cả vị trí xuất hiện của pattern trong text (tuần tự).
// Quy ước (theo header đã thống nhất):
//   - mẫu rỗng                      -> ném std::invalid_argument
//   - mẫu dài hơn văn bản           -> trả về danh sách rỗng
//   - kết quả tăng dần, có khớp chồng lấn ("ABA" trong "ABABABA" -> 0, 2, 4)
//   - timings khác nullptr          -> điền thời gian tiền xử lý và tìm kiếm
// Độ phức tạp O(N + M).
// -----------------------------------------------------------------------------
std::vector<size_t> searchKMP(const std::vector<char>& text, const std::string& pattern,
                              SearchTimings* timings)
{
    if (pattern.empty())                                     // kiểm tra đầu vào
        throw std::invalid_argument("Mẫu tìm kiếm rỗng");

    std::vector<size_t> result;                              // danh sách vị trí tìm thấy
    if (pattern.size() > text.size())                        // mẫu dài hơn văn bản -> không thể khớp
        return result;

    Timer t;                                                 // bắt đầu đo pha tiền xử lý
    const std::vector<int> lps = buildLPS(pattern);          // xây bảng LPS: O(M)
    if (timings != nullptr)
        timings->preprocess = t.elapsed();                   // ghi thời gian tiền xử lý (giây)

    t.reset();                                               // bắt đầu đo pha tìm kiếm
    // Quét toàn bộ văn bản [0, N), giữ mọi lần khớp (ownEnd = N), vị trí không cần dịch (base = 0)
    kmpScan(text.data(), 0, text.size(), text.size(), 0, pattern, lps, result);
    if (timings != nullptr)
        timings->search = t.elapsed();                       // ghi thời gian tìm kiếm (giây)

    return result;                                           // đã tăng dần vì i chỉ tăng
}