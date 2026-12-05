#include "io/FileReader.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace
{

[[noreturn]] void fail(const std::string& what, const std::string& filename)
{
    std::string msg = what + ": '" + filename + "'";
    if (errno != 0)
        msg += " (" + std::string(std::strerror(errno)) + ")";
    throw std::runtime_error(msg);
}

// Mở tệp ở chế độ binary. Trên Windows chuyển đường dẫn UTF-8 sang UTF-16 để
// mở được cả tên tệp có dấu tiếng Việt.
std::FILE* openBinary(const std::string& filename)
{
    errno = 0;
#ifdef _WIN32
    int len = MultiByteToWideChar(CP_UTF8, 0, filename.c_str(), -1, nullptr, 0);
    if (len <= 0)
        fail("Đường dẫn không hợp lệ (không phải UTF-8)", filename);
    std::wstring wide(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, filename.c_str(), -1, wide.data(), len);
    std::FILE* f = _wfopen(wide.c_str(), L"rb");
#else
    std::FILE* f = std::fopen(filename.c_str(), "rb");
#endif
    if (!f)
        fail("Không mở được tệp", filename);
    return f;
}

int seek64(std::FILE* f, uint64_t offset)
{
#ifdef _WIN32
    return _fseeki64(f, static_cast<long long>(offset), SEEK_SET);
#else
    return fseeko(f, static_cast<off_t>(offset), SEEK_SET);
#endif
}

uint64_t sizeOfOpenFile(std::FILE* f, const std::string& filename)
{
#ifdef _WIN32
    if (_fseeki64(f, 0, SEEK_END) != 0)
        fail("Không seek được tới cuối tệp", filename);
    long long pos = _ftelli64(f);
#else
    if (fseeko(f, 0, SEEK_END) != 0)
        fail("Không seek được tới cuối tệp", filename);
    long long pos = static_cast<long long>(ftello(f));
#endif
    if (pos < 0)
        fail("Không lấy được kích thước tệp", filename);
    if (seek64(f, 0) != 0)
        fail("Không seek được về đầu tệp", filename);
    return static_cast<uint64_t>(pos);
}

// Đọc đúng `length` byte (hoặc tới cuối tệp) theo từng phần để tránh một lần
// gọi fread quá lớn.
size_t readFully(std::FILE* f, char* dst, size_t length, const std::string& filename)
{
    constexpr size_t kPiece = size_t(64) << 20;  // 64 MiB
    size_t done = 0;
    while (done < length)
    {
        size_t want = std::min(kPiece, length - done);
        size_t got = std::fread(dst + done, 1, want, f);
        done += got;
        if (got < want)
        {
            if (std::ferror(f))
                fail("Lỗi khi đọc tệp", filename);
            break;  // EOF
        }
    }
    return done;
}

struct FileCloser
{
    std::FILE* f;
    ~FileCloser()
    {
        if (f)
            std::fclose(f);
    }
};

int hexValue(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

}  // namespace

uint64_t getFileSize(const std::string& filename)
{
    std::FILE* f = openBinary(filename);
    FileCloser closer{f};
    return sizeOfOpenFile(f, filename);
}

std::vector<char> readAllFile(const std::string& filename)
{
    std::FILE* f = openBinary(filename);
    FileCloser closer{f};
    uint64_t size = sizeOfOpenFile(f, filename);
    if (size > static_cast<uint64_t>(SIZE_MAX))
        fail("Tệp quá lớn để nạp vào bộ nhớ", filename);

    std::vector<char> data(static_cast<size_t>(size));
    size_t got = readFully(f, data.data(), data.size(), filename);
    if (got != data.size())
        fail("Tệp bị thay đổi trong khi đọc (đọc thiếu byte)", filename);
    return data;
}

std::vector<char> readFileRange(const std::string& filename, size_t start, size_t length)
{
    FileRangeReader reader(filename);
    std::vector<char> buffer;
    reader.readAt(start, length, buffer);
    return buffer;
}

// ---------------------------------------------------------------------------
// FileRangeReader
// ---------------------------------------------------------------------------

FileRangeReader::FileRangeReader(const std::string& filename)
    : file_(openBinary(filename)), filename_(filename)
{
    try
    {
        size_ = sizeOfOpenFile(file_, filename_);
    }
    catch (...)
    {
        std::fclose(file_);
        file_ = nullptr;
        throw;
    }
}

FileRangeReader::~FileRangeReader()
{
    if (file_)
        std::fclose(file_);
}

FileRangeReader::FileRangeReader(FileRangeReader&& other) noexcept
    : file_(std::exchange(other.file_, nullptr)),
      size_(other.size_),
      filename_(std::move(other.filename_))
{
}

FileRangeReader& FileRangeReader::operator=(FileRangeReader&& other) noexcept
{
    if (this != &other)
    {
        if (file_)
            std::fclose(file_);
        file_ = std::exchange(other.file_, nullptr);
        size_ = other.size_;
        filename_ = std::move(other.filename_);
    }
    return *this;
}

size_t FileRangeReader::readAt(uint64_t offset, size_t length, char* dst)
{
    if (!file_)
        throw std::logic_error("FileRangeReader đã bị move, không còn tệp để đọc");
    if (offset >= size_ || length == 0)
        return 0;
    size_t available = static_cast<size_t>(std::min<uint64_t>(length, size_ - offset));
    errno = 0;
    if (seek64(file_, offset) != 0)
        fail("Không seek được tới offset " + std::to_string(offset), filename_);
    return readFully(file_, dst, available, filename_);
}

void FileRangeReader::readAt(uint64_t offset, size_t length, std::vector<char>& buffer)
{
    size_t available = 0;
    if (offset < size_)
        available = static_cast<size_t>(std::min<uint64_t>(length, size_ - offset));
    buffer.resize(available);
    size_t got = readAt(offset, available, buffer.data());
    buffer.resize(got);
}

// ---------------------------------------------------------------------------
// Định dạng dữ liệu của đồ án
// ---------------------------------------------------------------------------

std::string decodeHex(const std::string& hex)
{
    if (hex.size() % 2 != 0)
        throw std::invalid_argument("Chuỗi hex có số ký tự lẻ");
    std::string out(hex.size() / 2, '\0');
    for (size_t i = 0; i < out.size(); ++i)
    {
        int hi = hexValue(hex[2 * i]);
        int lo = hexValue(hex[2 * i + 1]);
        if (hi < 0 || lo < 0)
            throw std::invalid_argument("Ký tự không phải hex tại vị trí " + std::to_string(2 * i));
        out[i] = static_cast<char>((hi << 4) | lo);
    }
    return out;
}

std::vector<std::string> readPatternsHex(const std::string& filename, size_t maxCount)
{
    std::vector<char> raw = readAllFile(filename);
    std::vector<std::string> patterns;
    size_t pos = 0;
    while (pos < raw.size() && (maxCount == 0 || patterns.size() < maxCount))
    {
        size_t end = pos;
        while (end < raw.size() && raw[end] != '\n')
            ++end;
        size_t lineEnd = end;
        if (lineEnd > pos && raw[lineEnd - 1] == '\r')
            --lineEnd;
        if (lineEnd > pos)  // bỏ qua dòng trống
        {
            std::string hex(raw.data() + pos, lineEnd - pos);
            try
            {
                patterns.push_back(decodeHex(hex));
            }
            catch (const std::invalid_argument& e)
            {
                throw std::runtime_error("Dòng mẫu " + std::to_string(patterns.size()) + " trong '" +
                                         filename + "' không hợp lệ: " + e.what());
            }
        }
        pos = end + 1;
    }
    return patterns;
}

std::vector<uint64_t> readPositionsU64(const std::string& filename)
{
    std::vector<char> raw = readAllFile(filename);
    if (raw.size() % 8 != 0)
        throw std::runtime_error("Tệp vị trí không chia hết cho 8 byte: '" + filename + "'");
    std::vector<uint64_t> positions(raw.size() / 8);
    const auto* bytes = reinterpret_cast<const unsigned char*>(raw.data());
    for (size_t i = 0; i < positions.size(); ++i)
    {
        uint64_t v = 0;
        for (int b = 7; b >= 0; --b)
            v = (v << 8) | bytes[8 * i + static_cast<size_t>(b)];  // little-endian
        positions[i] = v;
    }
    return positions;
}
