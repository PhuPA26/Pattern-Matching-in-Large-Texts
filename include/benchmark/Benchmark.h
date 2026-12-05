#pragma once

// Tiện ích benchmark — TV3.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Thông tin build/máy để ghi kèm kết quả.
std::string compilerInfo();      // ví dụ "GCC 12.1.0"
std::string compileFlags();      // cờ tối ưu khi build
std::string implementationOf(const std::string& unit);  // "real" hoặc "stub"

// Bộ nhớ đỉnh của tiến trình (MiB), -1 nếu không lấy được.
double peakMemoryMiB();

// Băm FNV-1a 64-bit của danh sách vị trí — dùng để so nhanh kết quả giữa các lần chạy/phiên bản.
uint64_t hashPositions(const std::vector<size_t>& positions, uint64_t seed = 1469598103934665603ULL);

// So sánh với đáp án pXXXX.u64. Vì tệp đầu vào có thể là bản cắt đầu (prefix)
// của corpus gốc, chỉ giữ các vị trí đáp án có pos + patternLen <= fileBytes.
// Trả về "ok", "fail" hoặc "na" (không có đáp án).
std::string verifyAgainstTruth(const std::vector<size_t>& positions,
                               const std::string& truthFile,
                               size_t patternLen,
                               uint64_t fileBytes,
                               std::string* detail = nullptr);

// Thống kê đơn giản để in nhanh ra màn hình (phân tích chính làm bằng Python).
struct QuickStats
{
    double median = 0, min = 0, max = 0;
};
QuickStats quickStats(std::vector<double> values);

// Ghi CSV: tạo tệp + header nếu chưa có, sau đó append từng dòng.
class CsvWriter
{
public:
    CsvWriter(const std::string& path, const std::vector<std::string>& header);
    void row(const std::vector<std::string>& cells);

private:
    std::string path_;
};

// Định dạng số cho CSV; giá trị < 0 (không đo) -> ô trống.
std::string fmtSeconds(double s);
std::string fmtDouble(double v, int precision = 6);
std::string nowIso8601();

// Phân tích "1,2,4" hoặc "64K,1M,4M" thành danh sách số.
std::vector<long long> parseList(const std::string& s);
long long parseSize(const std::string& s);  // hỗ trợ hậu tố K, M, G (lũy thừa 1024)
