// Kiểm thử tích vô hướng — bài chung A1 (TV3 kiểm thử code của TV1, TV2).

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>
#include <vector>

#include <omp.h>

#include "TestUtil.h"
#include "benchmark/Benchmark.h"
#include "vector/DotProduct.h"

namespace
{

bool close(double a, double b, double relTol)
{
    double scale = std::max({1.0, std::fabs(a), std::fabs(b)});
    return std::fabs(a - b) <= relTol * scale;
}

void testSmall()
{
    CHECK_EQ(dotProductSequential({}, {}), 0.0);
    CHECK_EQ(dotProductParallel({}, {}), 0.0);
    CHECK_EQ(dotProductSequential({1, 2, 3}, {4, 5, 6}), 32.0);
    CHECK_EQ(dotProductParallel({1, 2, 3}, {4, 5, 6}), 32.0);
    CHECK_EQ(dotProductParallel({2.5}, {-4}), -10.0);
    CHECK_THROWS(dotProductSequential({1, 2}, {1}), std::invalid_argument);
    CHECK_THROWS(dotProductParallel({1, 2}, {1}), std::invalid_argument);
}

void testExactIntegers()
{
    // Số nguyên nhỏ -> mọi thứ tự cộng đều cho kết quả chính xác tuyệt đối.
    const size_t n = 1000003;
    std::vector<double> A(n), B(n);
    double expected = 0;
    for (size_t i = 0; i < n; ++i)
    {
        A[i] = static_cast<double>(i % 7) - 3;
        B[i] = static_cast<double>(i % 5) - 2;
        expected += A[i] * B[i];
    }
    for (int t : {1, 2, 3, 4, 8, 12})
    {
        omp_set_num_threads(t);
        CHECK_EQ(dotProductParallel(A, B), expected);
    }
    CHECK_EQ(dotProductSequential(A, B), expected);
}

void testRandomVsSequential()
{
    std::mt19937_64 rng(42);
    std::uniform_real_distribution<double> d(-1, 1);
    for (size_t n : {size_t(1), size_t(7), size_t(1000), size_t(2000000)})
    {
        std::vector<double> A(n), B(n);
        for (size_t i = 0; i < n; ++i)
        {
            A[i] = d(rng);
            B[i] = d(rng);
        }
        double seq = dotProductSequential(A, B);
        for (int t : {1, 2, 4, 8})
        {
            omp_set_num_threads(t);
            // Thứ tự cộng khác nhau -> cho phép sai số nhỏ, không so bằng tuyệt đối.
            CHECK(close(dotProductParallel(A, B), seq, 1e-9));
        }
    }
}

}  // namespace

int main()
{
    std::cout << "DotProductSequential=" << implementationOf("DotProductSequential")
              << " DotProductParallel=" << implementationOf("DotProductParallel") << "\n";
    testSmall();
    testExactIntegers();
    testRandomVsSequential();
    return testutil::finish("test_dot_product");
}
