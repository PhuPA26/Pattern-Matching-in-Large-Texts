#pragma once

// Module đọc tệp — TV3.
// Mọi hàm đọc ở chế độ binary (không đổi CRLF), dùng offset 64-bit nên đọc
// được tệp > 2 GB. Lỗi mở/đọc -> std::runtime_error kèm tên tệp.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// Kích thước tệp tính bằng byte.
uint64_t getFileSize(const std::string& filename);

// Đọc toàn bộ tệp vào bộ nhớ.
std::vector<char> readAllFile(const std::string& filename);

// Đọc tối đa `length` byte bắt đầu từ `start`.
// Nếu vùng vượt quá cuối tệp, chỉ trả về phần có thật (có thể rỗng khi start >= size).
// Mỗi lần gọi mở/đóng tệp; khi đọc nhiều khối nên dùng FileRangeReader.
std::vector<char> readFileRange(const std::string& filename, size_t start, size_t length);

// Giữ một handle tệp mở để đọc nhiều vùng liên tiếp.
// KHÔNG chia sẻ một đối tượng giữa nhiều luồng: mỗi luồng tạo đối tượng riêng.
class FileRangeReader
{
public:
    explicit FileRangeReader(const std::string& filename);
    ~FileRangeReader();

    FileRangeReader(const FileRangeReader&) = delete;
    FileRangeReader& operator=(const FileRangeReader&) = delete;
    FileRangeReader(FileRangeReader&& other) noexcept;
    FileRangeReader& operator=(FileRangeReader&& other) noexcept;

    uint64_t size() const { return size_; }
    const std::string& filename() const { return filename_; }

    // Đọc vào dst, trả về số byte thực đọc (< length khi chạm cuối tệp).
    size_t readAt(uint64_t offset, size_t length, char* dst);

    // Đọc vào buffer; buffer được resize về đúng số byte thực đọc.
    // Tái sử dụng cùng một buffer giữa các lần gọi để tránh cấp phát lại.
    void readAt(uint64_t offset, size_t length, std::vector<char>& buffer);

private:
    std::FILE* file_ = nullptr;
    uint64_t size_ = 0;
    std::string filename_;
};

// ---------------------------------------------------------------------------
// Đọc các định dạng trong data/ (xem data/README.md)
// ---------------------------------------------------------------------------

// Đọc data/patterns/<id>.hex.txt: mỗi dòng một mẫu dạng hex. Lấy tối đa
// `maxCount` dòng đầu (0 = tất cả). Dòng thứ i (từ 0) là mẫu pXXXX với XXXX = i.
std::vector<std::string> readPatternsHex(const std::string& filename, size_t maxCount = 0);

// Giải mã một chuỗi hex (chữ hoa hoặc thường) thành byte.
std::string decodeHex(const std::string& hex);

// Đọc data/ground_truth/positions/<id>/pXXXX.u64: dãy uint64 little-endian.
std::vector<uint64_t> readPositionsU64(const std::string& filename);
