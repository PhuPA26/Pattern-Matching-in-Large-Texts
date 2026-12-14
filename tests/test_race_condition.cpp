// Kiểm tra race condition cho code song song của TV2:
//   searchKMPParallel, searchKMPStreaming, dotProductParallel.
//
// Trên Windows/MinGW không có ThreadSanitizer, nên đây là test kiểu "stress":
//   - chạy LẶP LẠI nhiều lần, với số luồng lớn hơn số lõi (hệ điều hành phải
//     chen ngang các luồng ở những thời điểm khác nhau -> mỗi lần chạy một
//     kiểu xen kẽ khác nhau),
//   - dữ liệu có RẤT NHIỀU lần khớp / số hạng khác 0, để một lần ghi bị mất
//     (lost update) hoặc hai luồng ghi chồng lên nhau sẽ làm sai kết quả,
//   - so sánh CHÍNH XÁC với bản tuần tự: KMP phải ra đúng cùng dãy vị trí,
//     tích vô hướng dùng số nguyên nhỏ nên tổng đúng tuyệt đối với mọi thứ tự cộng.
// Race có thể không lộ ra ở mọi lần chạy, nên test này giảm rủi ro chứ không
// chứng minh không có race. Phần phân tích nằm ở docs/race_condition.md.

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include <omp.h>

#include "TestUtil.h"
#include "search/KMPParallel.h"
#include "search/KMPSequential.h"
#include "search/KMPStreaming.h"
#include "vector/DotProduct.h"

namespace
{

using Positions = std::vector<size_t>;

// Nhiều luồng hơn số lõi để tăng số kiểu xen kẽ
const std::vector<int> kThreads = {2, 3, 4, 8, 16, 32, 64};

long long g_runs = 0;  // tổng số lần gọi hàm song song

std::vector<char> bytes(const std::string& s) { return std::vector<char>(s.begin(), s.end()); }

void expectSame(const Positions& got, const Positions& expected, const std::string& label)
{
    ++g_runs;
    CHECK(got == expected);
    static int shown = 0;
    if (got != expected && shown++ < 10)  // in tối đa 10 lỗi đầu
        std::cerr << "  " << label << ": nhận " << got.size() << " vị trí "
                  << testutil::toString(got, 6) << ", cần " << expected.size() << " vị trí "
                  << testutil::toString(expected, 6) << "\n";
}

// Các dãy 'a' dài ngẫu nhiên ngăn bởi 'b': mẫu "aaa" khớp chồng lấn dày đặc
// và cắt qua ranh giới khối rất thường xuyên.
std::string makeRuns(size_t n, unsigned seed)
{
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> len(1, 40);
    std::string s;
    s.reserve(n + 41);
    while (s.size() < n)
    {
        s.append(static_cast<size_t>(len(rng)), 'a');
        s.push_back('b');
    }
    s.resize(n);
    return s;
}

// Chuỗi ngẫu nhiên trên {a, b}: mẫu "abab" có tự chồng lấn.
std::string makeAB(size_t n, unsigned seed)
{
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> bit(0, 1);
    std::string s(n, 'a');
    for (char& c : s)
        c = bit(rng) ? 'b' : 'a';
    return s;
}

struct Case
{
    std::string name;
    std::string text;
    std::string pattern;
};

std::vector<Case> makeCases(size_t n)
{
    return {
        {"runs/aaa", makeRuns(n, 1), "aaa"},
        {"ab/abab", makeAB(n, 2), "abab"},
        {"ab/aba", makeAB(n, 3), "aba"},
        {"same/a", std::string(n, 'a'), "a"},  // MỌI vị trí đều khớp: số lần ghi kết quả lớn nhất
    };
}

// --- KMP song song trên RAM --------------------------------------------------
void testKMPParallel()
{
    const int repeats = 10;
    const std::vector<size_t> chunks = {1, 7, 4096, size_t(1) << 16};
    for (const Case& c : makeCases(size_t(1) << 21))  // 2 MiB
    {
        const std::vector<char> text = bytes(c.text);
        const Positions expected = searchKMP(text, c.pattern);
        for (int t : kThreads)
            for (size_t chunk : chunks)
                for (int r = 0; r < repeats; ++r)
                {
                    SearchTimings timings;  // điền timings cũng phải an toàn
                    expectSame(searchKMPParallel(text, c.pattern, t, chunk, r % 2 ? &timings : nullptr),
                               expected,
                               "parallel " + c.name + " t=" + std::to_string(t) + " chunk=" + std::to_string(chunk));
                }
    }
}

// --- KMP đọc theo khối ---------------------------------------------------------
void testKMPStreaming(const testutil::TempDir& dir)
{
    const int repeats = 5;
    // Khối nhỏ trên tệp nhỏ (rất nhiều lần đọc xen kẽ), khối lớn trên tệp lớn.
    struct Setup
    {
        size_t n;
        std::vector<size_t> chunks;
    };
    const std::vector<Setup> setups = {
        {size_t(1) << 16, {1, 7, 64, 4096}},
        {size_t(1) << 21, {4096, size_t(1) << 16, size_t(1) << 20}},
    };
    for (const Setup& s : setups)
        for (const Case& c : makeCases(s.n))
        {
            const std::string path = dir.file("stream.txt", c.text);
            const Positions expected = searchKMP(bytes(c.text), c.pattern);
            for (int t : kThreads)
                for (size_t chunk : s.chunks)
                    for (int r = 0; r < repeats; ++r)
                    {
                        SearchTimings timings;
                        expectSame(searchKMPStreaming(path, c.pattern, t, chunk, r % 2 ? &timings : nullptr),
                                   expected,
                                   "streaming " + c.name + " n=" + std::to_string(s.n) + " t=" +
                                       std::to_string(t) + " chunk=" + std::to_string(chunk));
                    }
        }
}

// Số luồng lớn hơn số khối: một số luồng không có việc, kết quả vẫn phải đúng.
void testMoreThreadsThanChunks(const testutil::TempDir& dir)
{
    const std::string text = "aaaaaaaaaa";  // 10 byte, "aa" khớp 9 lần
    const Positions expected = searchKMP(bytes(text), "aa");
    const std::string path = dir.file("tiny.txt", text);
    for (int t : {16, 64, 256})
        for (size_t chunk : {size_t(1), size_t(3), size_t(100)})
        {
            expectSame(searchKMPParallel(bytes(text), "aa", t, chunk), expected, "parallel tiny t=" + std::to_string(t));
            expectSame(searchKMPStreaming(path, "aa", t, chunk), expected, "streaming tiny t=" + std::to_string(t));
        }
}

// Lỗi xảy ra bên trong vùng song song (tệp bị xóa sau khi đã lấy kích thước thì
// khó dựng lại), nên kiểm tra lỗi ở đầu vào: phải ném exception, không được treo
// hay gọi std::terminate.
void testStreamingErrors(const testutil::TempDir& dir)
{
    for (int t : {2, 8, 32})
        CHECK_THROWS(searchKMPStreaming(dir.path("khong_ton_tai.txt"), "a", t, 4), std::runtime_error);
}

// --- Tích vô hướng ------------------------------------------------------------
void testDotProduct()
{
    // Số nguyên nhỏ: tổng chính xác tuyệt đối với MỌI thứ tự cộng, nên chỉ cần một
    // lần cộng bị mất (race trên biến tổng) là kết quả lệch -> so sánh bằng ==.
    const size_t n = 3000017;
    std::vector<double> A(n), B(n);
    for (size_t i = 0; i < n; ++i)
    {
        A[i] = static_cast<double>(i % 11) + 1;  // luôn khác 0
        B[i] = static_cast<double>(i % 7) - 3;
    }
    const double expected = dotProductSequential(A, B);
    for (int t : kThreads)
    {
        omp_set_num_threads(t);
        for (int r = 0; r < 30; ++r)
        {
            ++g_runs;
            const double got = dotProductParallel(A, B);
            CHECK_EQ(got, expected);
            static int shown = 0;
            if (got != expected && shown++ < 10)
                std::cerr << "  dot t=" << t << ": nhận " << got << ", cần " << expected << "\n";
        }
    }

    // Số thực ngẫu nhiên: thứ tự cộng thay đổi nên chỉ so với sai số tương đối.
    std::mt19937_64 rng(7);
    std::uniform_real_distribution<double> d(-1, 1);
    for (size_t i = 0; i < n; ++i)
    {
        A[i] = d(rng);
        B[i] = d(rng);
    }
    const double seq = dotProductSequential(A, B);
    for (int t : kThreads)
    {
        omp_set_num_threads(t);
        for (int r = 0; r < 10; ++r)
        {
            ++g_runs;
            const double got = dotProductParallel(A, B);
            CHECK(std::fabs(got - seq) <= 1e-9 * std::max(1.0, std::fabs(seq)));
        }
    }
}

}  // namespace

int main()
{
    testutil::TempDir dir("race");
    testKMPParallel();
    testKMPStreaming(dir);
    testMoreThreadsThanChunks(dir);
    testStreamingErrors(dir);
    testDotProduct();
    std::cout << "Da chay " << g_runs << " lan ham song song (toi da " << kThreads.back()
              << " luong, may co " << omp_get_num_procs() << " CPU logic)\n";
    return testutil::finish("test_race_condition");
}
