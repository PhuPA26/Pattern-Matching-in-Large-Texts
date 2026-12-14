#pragma once
#include <cstddef>   // size_t
#include <string>    // std::string
#include <vector>    // std::vector

// Quét text[begin, end) bằng KMP và ghi vị trí bắt đầu của các lần khớp vào out.
//   text   : con trỏ tới đầu bộ đệm chứa văn bản
//   begin  : chỉ số bắt đầu quét (tính trong bộ đệm)
//   end    : chỉ số kết thúc quét (không tính end)
//   ownEnd : chỉ GIỮ các lần khớp có vị trí bắt đầu < ownEnd
//            (bản tuần tự truyền ownEnd = độ dài văn bản -> giữ tất cả;
//             bản song song dùng để không báo trùng ở ranh giới khối)
//   base   : số cộng thêm vào vị trí trước khi ghi (đổi vị trí trong bộ đệm
//            thành vị trí trong tệp; bản tuần tự truyền 0)
//   pattern: mẫu cần tìm
//   lps    : bảng LPS của mẫu (tính sẵn bằng buildLPS)
//   out    : vector nhận kết quả, ghi thêm vào cuối theo thứ tự tăng dần
inline void kmpScan(const char* text, size_t begin, size_t end, size_t ownEnd, size_t base,
                    const std::string& pattern, const std::vector<int>& lps,
                    std::vector<size_t>& out)
{
    const size_t m = pattern.size();                 // độ dài mẫu
    size_t j = 0;                                    // số ký tự đầu của mẫu đang khớp liên tiếp
    for (size_t i = begin; i < end; ++i)             // duyệt từng ký tự văn bản, i KHÔNG bao giờ lùi
    {
        // Dừng sớm (TV2): i - j là vị trí bắt đầu của đoạn đang khớp dở và chỉ tăng dần.
        // Khi nó >= ownEnd thì mọi lần khớp tìm được từ đây đều bị bỏ (thuộc khối sau),
        // nên dừng luôn thay vì quét hết phần overlap. Bản tuần tự (ownEnd = N) không bao giờ vào nhánh này.
        if (i - j >= ownEnd)
            break;
        // Ký tự text[i] không khớp pattern[j]: lùi j về lps[j-1]
        // (độ dài tiền tố dài nhất của mẫu vẫn còn khớp), thử lại cho tới khi khớp hoặc j = 0.
        while (j > 0 && text[i] != pattern[j])
            j = static_cast<size_t>(lps[j - 1]);
        if (text[i] == pattern[j])                   // khớp thêm được 1 ký tự
            ++j;
        if (j == m)                                  // đã khớp đủ m ký tự -> tìm thấy một lần xuất hiện
        {
            const size_t start = i + 1 - m;          // vị trí bắt đầu của lần xuất hiện này
            if (start < ownEnd)                      // chỉ giữ nếu thuộc phần mình "sở hữu"
                out.push_back(base + start);         // ghi vị trí (đã cộng base)
            j = static_cast<size_t>(lps[j - 1]);     // không về 0 mà về lps[m-1] để bắt cả khớp chồng lấn
        }
    }
}