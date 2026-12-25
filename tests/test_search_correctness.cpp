// Kiểm thử tính đúng của ba phiên bản tìm kiếm (TV3 kiểm thử code của TV1, TV2).
//
// Đối chiếu searchKMP, searchKMPParallel, searchKMPStreaming với:
//   1) các ca viết tay trong kế hoạch (mục 5.1),
//   2) data/fixtures/cases.json,
//   3) hàng nghìn chuỗi ngẫu nhiên nhỏ so với tìm vét cạn, với chunkSize rất nhỏ
//      (1 .. M+3) để ép mẫu cắt qua ranh giới khối.
//   4) chunkSize cực lớn (tràn số khi tính số khối) và hết RAM trong vùng song song.
// Khi còn dùng stub, test vẫn chạy nhưng chưa nói gì về code thật.

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "TestUtil.h"
#include "benchmark/Benchmark.h"
#include "io/FileReader.h"
#include "search/KMPParallel.h"
#include "search/KMPSequential.h"
#include "search/KMPStreaming.h"
#include "utils/NaiveSearch.h"

// Giả lập hết RAM: mọi lần xin vùng nhớ lớn hơn ngưỡng đều ném std::bad_alloc.
// Mặc định ngưỡng là SIZE_MAX nên các test khác không bị ảnh hưởng.
static std::atomic<size_t> g_allocLimit{SIZE_MAX};

void* operator new(std::size_t size)
{
    if (size > g_allocLimit.load(std::memory_order_relaxed))
        throw std::bad_alloc();
    if (void* p = std::malloc(size ? size : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

namespace
{

using Positions = std::vector<size_t>;

std::vector<char> bytes(const std::string& s) { return std::vector<char>(s.begin(), s.end()); }

// Chạy cả ba phiên bản trên một văn bản và so với đáp án.
void checkAllVersions(const testutil::TempDir& dir, const std::string& text, const std::string& pattern,
                      const Positions& expected, const std::vector<size_t>& chunks, const std::vector<int>& threads,
                      const std::string& label)
{
    auto report = [&](const std::string& who, const Positions& got) {
        if (got != expected)
            std::cerr << "  [" << label << "] " << who << ": nhận " << testutil::toString(got) << ", cần "
                      << testutil::toString(expected) << "\n";
    };

    Positions seq = searchKMP(bytes(text), pattern);
    CHECK(seq == expected);
    report("searchKMP", seq);

    std::string path = dir.file("case.txt", text);
    for (int t : threads)
        for (size_t c : chunks)
        {
            Positions par = searchKMPParallel(bytes(text), pattern, t, c);
            CHECK(par == expected);
            report("searchKMPParallel(t=" + std::to_string(t) + ", chunk=" + std::to_string(c) + ")", par);

            Positions st = searchKMPStreaming(path, pattern, t, c);
            CHECK(st == expected);
            report("searchKMPStreaming(t=" + std::to_string(t) + ", chunk=" + std::to_string(c) + ")", st);
        }
}

void testHandWrittenCases(const testutil::TempDir& dir)
{
    const std::vector<size_t> chunks = {1, 2, 3, 4, 5, 6, 7, 64, 1 << 20};
    const std::vector<int> threads = {1, 2, 3, 4};
    struct Case
    {
        std::string text, pattern;
        Positions expected;
    };
    const std::vector<Case> cases = {
        {"ABCDE", "BC", {1}},
        {"ABCABCABC", "ABC", {0, 3, 6}},
        {"AAAAA", "AAA", {0, 1, 2}},
        {"ABCDE", "XYZ", {}},
        {"ABC", "ABCDE", {}},
        {"", "A", {}},
        {"ABABCABCABABABC", "ABC", {2, 5, 12}},
        {"ABABABA", "ABA", {0, 2, 4}},
        {"A", "A", {0}},
        {std::string("a\0b\0a\0b", 7), std::string("\0b", 2), {1, 5}},  // byte 0 trong văn bản/mẫu
        {"x\r\ny\r\n", "\r\n", {1, 4}},
        {"AABAACAADAABAABA", "AABA", {0, 9, 12}},
    };
    for (size_t i = 0; i < cases.size(); ++i)
        checkAllVersions(dir, cases[i].text, cases[i].pattern, cases[i].expected, chunks, threads,
                         "ca " + std::to_string(i));
}

void testInvalidArguments()
{
    std::vector<char> text = bytes("ABC");
    CHECK_THROWS(searchKMP(text, ""), std::invalid_argument);
    CHECK_THROWS(searchKMPParallel(text, "", 2, 4), std::invalid_argument);
    CHECK_THROWS(searchKMPParallel(text, "A", 0, 4), std::invalid_argument);
    CHECK_THROWS(searchKMPParallel(text, "A", 2, 0), std::invalid_argument);
}

// chunkSize gần giới hạn của size_t: (totalPositions + chunkSize - 1) tràn số, phải chia trước rồi mới cộng.
void testHugeChunk(const testutil::TempDir& dir)
{
    checkAllVersions(dir, "ABABABABABABABABABAB", "ABA", {0, 2, 4, 6, 8, 10, 12, 14, 16},
                     {SIZE_MAX, SIZE_MAX - 1, SIZE_MAX - 17, SIZE_MAX / 2 + 1}, {1, 2, 4}, "chunk cực lớn");
}

// Hết RAM khi push_back trong vùng song song: phải ném exception ra nơi gọi, không được std::terminate.
void testOutOfMemoryInParallelRegion(const testutil::TempDir& dir)
{
    const std::string s(256 * 1024, 'a');  // mẫu "a" khớp ở mọi vị trí -> vector kết quả rất lớn
    const std::vector<char> text = bytes(s);
    const std::string path = dir.file("oom.txt", s);
    const Positions expected = searchKMP(text, "a");
    for (int t : {1, 2, 4, 8})
    {
        g_allocLimit = 64 * 1024;
        CHECK_THROWS(searchKMPParallel(text, "a", t, 4096), std::bad_alloc);
        CHECK_THROWS(searchKMPStreaming(path, "a", t, 4096), std::runtime_error);
        g_allocLimit = SIZE_MAX;
        // Sau lỗi, gọi lại vẫn cho kết quả đúng
        CHECK(searchKMPParallel(text, "a", t, 4096) == expected);
        CHECK(searchKMPStreaming(path, "a", t, 4096) == expected);
    }
}

void testLPS()
{
    CHECK(buildLPS("AAACAAAA") == (std::vector<int>{0, 1, 2, 0, 1, 2, 3, 3}));
    CHECK(buildLPS("ABABCABAB") == (std::vector<int>{0, 0, 1, 2, 0, 1, 2, 3, 4}));
    CHECK(buildLPS("ABCD") == (std::vector<int>{0, 0, 0, 0}));
    CHECK(buildLPS("A") == (std::vector<int>{0}));
}

// Đọc data/fixtures/cases.json (định dạng cố định, không cần thư viện JSON).
void testFixtures(const testutil::TempDir& dir)
{
    const std::string base = std::string(PTS_DATA_DIR) + "/fixtures/";
    if (!std::filesystem::exists(base + "cases.json"))
    {
        std::cout << "  (bỏ qua fixtures: không có " << base << "cases.json)\n";
        return;
    }
    std::vector<char> raw = readAllFile(base + "cases.json");
    std::string json(raw.begin(), raw.end());

    auto stringField = [&](const std::string& key, size_t from, size_t& at) {
        size_t k = json.find("\"" + key + "\"", from);
        if (k == std::string::npos)
            return std::string();
        size_t q1 = json.find('"', json.find(':', k) + 1);
        size_t q2 = json.find('"', q1 + 1);
        at = q2 + 1;
        return json.substr(q1 + 1, q2 - q1 - 1);
    };

    size_t pos = 0, count = 0;
    while (true)
    {
        size_t at = 0;
        std::string file = stringField("file", pos, at);
        if (file.empty())
            break;
        std::string hex = stringField("pattern_hex", at, at);
        size_t lb = json.find('[', json.find("\"expected\"", at));
        size_t rb = json.find(']', lb);
        Positions expected;
        std::string list = json.substr(lb + 1, rb - lb - 1);
        size_t i = 0;
        while (i < list.size())
        {
            while (i < list.size() && !std::isdigit(static_cast<unsigned char>(list[i])))
                ++i;
            if (i >= list.size())
                break;
            size_t used = 0;
            expected.push_back(static_cast<size_t>(std::stoull(list.substr(i), &used)));
            i += used;
        }
        pos = rb + 1;

        std::vector<char> text = readAllFile(base + file);
        checkAllVersions(dir, std::string(text.begin(), text.end()), decodeHex(hex), expected, {1, 3, 8, 4096},
                         {1, 3}, "fixture " + file + " " + hex.substr(0, 16));
        ++count;
    }
    CHECK(count >= 7);
}

void testRandomAgainstNaive(const testutil::TempDir& dir)
{
    std::mt19937_64 rng(20261029);
    int cases = 0;
    for (int alphabet : {1, 2, 3, 4})
    {
        for (int iter = 0; iter < 150; ++iter)
        {
            std::uniform_int_distribution<int> lenText(0, 300), lenPat(1, 8), sym(0, alphabet - 1);
            std::string text(static_cast<size_t>(lenText(rng)), 'a');
            for (char& c : text)
                c = static_cast<char>('a' + sym(rng));
            std::string pattern(static_cast<size_t>(lenPat(rng)), 'a');
            for (char& c : pattern)
                c = static_cast<char>('a' + sym(rng));

            Positions expected = naiveSearch(bytes(text), pattern);
            const size_t m = pattern.size();
            checkAllVersions(dir, text, pattern, expected, {1, m > 1 ? m - 1 : 1, m, m + 1, m + 3, 37},
                             {1, 2, 3, 8}, "random a=" + std::to_string(alphabet) + " #" + std::to_string(iter));
            ++cases;
            if (testutil::failures() > 50)
                return;  // tránh in quá nhiều khi code sai
        }
    }
    CHECK(cases == 600);
}

}  // namespace

int main()
{
    std::cout << "KMPSequential=" << implementationOf("KMPSequential")
              << " KMPParallel=" << implementationOf("KMPParallel")
              << " KMPStreaming=" << implementationOf("KMPStreaming") << "\n";
    testutil::TempDir dir("search");
    testHandWrittenCases(dir);
    testInvalidArguments();
    testHugeChunk(dir);
    testOutOfMemoryInParallelRegion(dir);
    testLPS();
    testFixtures(dir);
    testRandomAgainstNaive(dir);
    return testutil::finish("test_search_correctness");
}
