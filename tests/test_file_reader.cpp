// Kiểm thử module đọc tệp (TV3).

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "TestUtil.h"
#include "io/FileReader.h"

namespace
{

std::vector<char> bytes(const std::string& s) { return std::vector<char>(s.begin(), s.end()); }

std::string makeContent(size_t n)
{
    // Có cả byte 0, CR, LF và byte > 127 để bắt lỗi đọc text-mode.
    std::string s(n, '\0');
    for (size_t i = 0; i < n; ++i)
        s[i] = static_cast<char>((i * 131 + 7) % 256);
    return s;
}

void testReadAll(const testutil::TempDir& dir)
{
    const std::string content("AB\r\nC\0D\xff\x80" "end", 12);
    std::string path = dir.file("mixed.bin", content);
    CHECK_EQ(getFileSize(path), content.size());
    CHECK(readAllFile(path) == bytes(content));

    std::string empty = dir.file("empty.bin", "");
    CHECK_EQ(getFileSize(empty), 0u);
    CHECK(readAllFile(empty).empty());

    // Tệp lớn hơn vài bộ đệm.
    std::string big = makeContent(3 * 1024 * 1024 + 17);
    std::string bigPath = dir.file("big.bin", big);
    CHECK(readAllFile(bigPath) == bytes(big));
}

void testReadRange(const testutil::TempDir& dir)
{
    std::string content = makeContent(1000);
    std::string path = dir.file("range.bin", content);

    CHECK(readFileRange(path, 0, 10) == bytes(content.substr(0, 10)));
    CHECK(readFileRange(path, 500, 123) == bytes(content.substr(500, 123)));
    CHECK(readFileRange(path, 995, 100) == bytes(content.substr(995)));  // cắt ở cuối tệp
    CHECK(readFileRange(path, 999, 1) == bytes(content.substr(999, 1)));
    CHECK(readFileRange(path, 1000, 5).empty());                         // start == size
    CHECK(readFileRange(path, 5000, 5).empty());                         // start > size
    CHECK(readFileRange(path, 10, 0).empty());
    CHECK(readFileRange(path, 0, 1000) == bytes(content));
}

void testRangeReaderClass(const testutil::TempDir& dir)
{
    std::string content = makeContent(10007);
    std::string path = dir.file("reader.bin", content);

    FileRangeReader reader(path);
    CHECK_EQ(reader.size(), content.size());

    // Đọc lần lượt theo khối có overlap, giống cách bản streaming sẽ làm.
    const size_t chunk = 1000, overlap = 6;
    std::vector<char> buffer;
    for (size_t start = 0; start < content.size(); start += chunk)
    {
        reader.readAt(start, chunk + overlap, buffer);
        size_t expectLen = std::min(chunk + overlap, content.size() - start);
        CHECK_EQ(buffer.size(), expectLen);
        CHECK(std::string(buffer.begin(), buffer.end()) == content.substr(start, expectLen));
    }

    // Đọc lùi / ngẫu nhiên.
    char raw[50];
    CHECK_EQ(reader.readAt(9000, 50, raw), 50u);
    CHECK(std::string(raw, 50) == content.substr(9000, 50));
    CHECK_EQ(reader.readAt(10, 50, raw), 50u);
    CHECK(std::string(raw, 50) == content.substr(10, 50));
    CHECK_EQ(reader.readAt(10000, 50, raw), 7u);
    CHECK_EQ(reader.readAt(20000, 50, raw), 0u);

    // Move.
    FileRangeReader moved = std::move(reader);
    CHECK_EQ(moved.size(), content.size());
    CHECK_EQ(moved.readAt(0, 50, raw), 50u);
}

void testConcurrentReaders(const testutil::TempDir& dir)
{
    // Mỗi luồng một FileRangeReader riêng — cách dùng đúng cho bản streaming.
    std::string content = makeContent(1 << 20);
    std::string path = dir.file("concurrent.bin", content);
    const int threads = 4;
    std::vector<int> ok(threads, 0);
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t)
    {
        pool.emplace_back([&, t] {
            FileRangeReader r(path);
            std::vector<char> buf;
            bool good = true;
            for (size_t start = static_cast<size_t>(t) * 4096; start < content.size(); start += threads * 4096)
            {
                r.readAt(start, 4096 + 31, buf);
                size_t n = std::min<size_t>(4096 + 31, content.size() - start);
                good = good && buf.size() == n && std::equal(buf.begin(), buf.end(), content.begin() + start);
            }
            ok[t] = good;
        });
    }
    for (auto& th : pool)
        th.join();
    for (int t = 0; t < threads; ++t)
        CHECK(ok[t]);
}

void testErrors(const testutil::TempDir& dir)
{
    std::string missing = dir.path("khong_ton_tai.bin");
    CHECK_THROWS(readAllFile(missing), std::runtime_error);
    CHECK_THROWS(getFileSize(missing), std::runtime_error);
    CHECK_THROWS(readFileRange(missing, 0, 1), std::runtime_error);
    CHECK_THROWS(FileRangeReader{missing}, std::runtime_error);
}

void testUtf8Path(const testutil::TempDir& dir)
{
    // Tên tệp có dấu tiếng Việt (UTF-8).
    std::string path = dir.dirString() + "/d\xe1\xbb\xaf_li\xe1\xbb\x87u.txt";  // "dữ_liệu.txt"
    {
        std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
        out << "xin chao";
    }
    CHECK(readAllFile(path) == bytes("xin chao"));
}

void testHexAndPositions(const testutil::TempDir& dir)
{
    CHECK_EQ(decodeHex(""), std::string());
    CHECK_EQ(decodeHex("414243"), std::string("ABC"));
    CHECK_EQ(decodeHex("0a0D"), std::string("\n\r"));
    CHECK_EQ(decodeHex("e1babf"), std::string("\xe1\xba\xbf"));
    CHECK_THROWS(decodeHex("414"), std::invalid_argument);
    CHECK_THROWS(decodeHex("4G"), std::invalid_argument);

    std::string list = dir.file("p.hex.txt", "414241\r\n0a0a\n\n2074686520\n");
    auto all = readPatternsHex(list);
    CHECK_EQ(all.size(), 3u);
    CHECK_EQ(all[0], std::string("ABA"));
    CHECK_EQ(all[1], std::string("\n\n"));
    CHECK_EQ(all[2], std::string(" the "));
    CHECK_EQ(readPatternsHex(list, 2).size(), 2u);

    std::string bad = dir.file("bad.hex.txt", "41\nzz\n");
    CHECK_THROWS(readPatternsHex(bad), std::runtime_error);

    std::string le;
    for (uint64_t v : {uint64_t(0), uint64_t(72), uint64_t(0x0102030405060708ULL)})
        for (int b = 0; b < 8; ++b)
            le.push_back(static_cast<char>((v >> (8 * b)) & 0xff));
    auto pos = readPositionsU64(dir.file("pos.u64", le));
    CHECK_EQ(pos.size(), 3u);
    CHECK_EQ(pos[1], 72u);
    CHECK_EQ(pos[2], 0x0102030405060708ULL);
    CHECK_THROWS(readPositionsU64(dir.file("odd.u64", "1234567")), std::runtime_error);
}

void testRealDataIfPresent()
{
    // Đối chiếu với tệp có sẵn trong data/ (nếu có).
    const std::string data = PTS_DATA_DIR;
    std::string tiny = data + "/fixtures/tiny.txt";
    if (std::filesystem::exists(tiny))
    {
        CHECK_EQ(getFileSize(tiny), 29u);
        auto t = readAllFile(tiny);
        CHECK(std::string(t.begin(), t.begin() + 7) == "ABABABA");
        CHECK(t[22] == '\r' && t[23] == '\n');  // CRLF phải được giữ nguyên
    }
    std::string truth = data + "/ground_truth/positions/english200/p0000.u64";
    if (std::filesystem::exists(truth))
    {
        auto p = readPositionsU64(truth);
        // Theo data/ground_truth/english200.json: count 1885635, 72 là vị trí đầu.
        CHECK_EQ(p.size(), 1885635u);
        CHECK_EQ(p.front(), 72u);
        CHECK_EQ(p.back(), 209715181u);
    }
    std::string pats = data + "/patterns/english200.hex.txt";
    if (std::filesystem::exists(pats))
    {
        auto p = readPatternsHex(pats, 10);
        CHECK_EQ(p.size(), 10u);
        CHECK_EQ(p[0], std::string(" the "));
    }
}

}  // namespace

int main()
{
    testutil::TempDir dir("file_reader");
    testReadAll(dir);
    testReadRange(dir);
    testRangeReaderClass(dir);
    testConcurrentReaders(dir);
    testErrors(dir);
    testUtf8Path(dir);
    testHexAndPositions(dir);
    testRealDataIfPresent();
    return testutil::finish("test_file_reader");
}
