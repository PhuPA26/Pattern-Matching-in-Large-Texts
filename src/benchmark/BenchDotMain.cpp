// pts_bench_dot — đo tích vô hướng (bài chung A1), mỗi lần chạy một dòng CSV. (TV3)
//
// Ví dụ:
//   pts_bench_dot --n 10000000 --mode par --threads 4 --repeat 5 --warmup 1 --csv results/raw/dot_runs.csv
//
// Tách thời gian: init_s (sinh dữ liệu, một lần mỗi tiến trình) và compute_s (mỗi lần chạy).
// Sai số được so với tổng tham chiếu tính bằng long double + Kahan (ngoài vùng đo).

#include <cmath>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include <omp.h>

#include "benchmark/Benchmark.h"
#include "benchmark/Timer.h"
#include "vector/DotProduct.h"

namespace
{

std::map<std::string, std::string> parseArgs(int argc, char** argv)
{
    std::map<std::string, std::string> args;
    for (int i = 1; i + 1 < argc; i += 2)
    {
        std::string key = argv[i];
        if (key.rfind("--", 0) != 0)
            throw std::invalid_argument("Tham số không hợp lệ: " + key);
        args[key.substr(2)] = argv[i + 1];
    }
    if (argc % 2 == 0)
        throw std::invalid_argument("Thiếu giá trị cho tham số cuối");
    return args;
}

std::string get(const std::map<std::string, std::string>& a, const std::string& k, const std::string& def)
{
    auto it = a.find(k);
    return it == a.end() ? def : it->second;
}

long double referenceDot(const std::vector<double>& A, const std::vector<double>& B)
{
    long double sum = 0, c = 0;  // Kahan
    for (size_t i = 0; i < A.size(); ++i)
    {
        long double y = static_cast<long double>(A[i]) * B[i] - c;
        long double t = sum + y;
        c = (t - sum) - y;
        sum = t;
    }
    return sum;
}

}  // namespace

int main(int argc, char** argv)
{
    try
    {
        if (argc == 1)
        {
            std::cout << "pts_bench_dot --n N --mode seq|par [--threads T] [--repeat R=5] [--warmup W=1]\n"
                         "              [--seed S=20261029] [--csv PATH] [--note TEXT]\n";
            return 0;
        }
        auto args = parseArgs(argc, argv);
        const size_t n = static_cast<size_t>(parseSize(get(args, "n", "1000000")));
        const std::string mode = get(args, "mode", "seq");
        if (mode != "seq" && mode != "par")
            throw std::invalid_argument("--mode phải là seq hoặc par");
        int threads = static_cast<int>(parseSize(get(args, "threads", "1")));
        if (mode == "seq")
            threads = 1;
        const int repeat = static_cast<int>(parseSize(get(args, "repeat", "5")));
        const int warmup = static_cast<int>(parseSize(get(args, "warmup", "1")));
        const unsigned long long seed = std::stoull(get(args, "seed", "20261029"));
        const std::string csvPath = get(args, "csv", "results/raw/dot_runs.csv");
        const std::string note = get(args, "note", "");

        const std::string unit = mode == "seq" ? "DotProductSequential" : "DotProductParallel";
        const std::string impl = implementationOf(unit);
        if (impl == "stub")
            std::cerr << "CANH BAO: " << unit << " dang la STUB — so lieu nay KHONG duoc dua vao bao cao.\n";

        // Khởi tạo dữ liệu (tuần tự, seed cố định để tái lập).
        Timer init;
        std::vector<double> A(n), B(n);
        std::mt19937_64 rng(seed);
        std::uniform_real_distribution<double> dist(-1.0, 1.0);
        for (size_t i = 0; i < n; ++i)
        {
            A[i] = dist(rng);
            B[i] = dist(rng);
        }
        const double initS = init.elapsed();
        const long double ref = referenceDot(A, B);

        omp_set_num_threads(threads);
        CsvWriter csv(csvPath, {"timestamp", "n", "mode", "impl", "threads", "run", "warmup", "init_s",
                                "compute_s", "result", "abs_err", "rel_err", "peak_mem_mib", "note"});

        std::vector<double> times;
        for (int r = 0; r < warmup + repeat; ++r)
        {
            Timer t;
            double result = mode == "seq" ? dotProductSequential(A, B) : dotProductParallel(A, B);
            double computeS = t.elapsed();
            long double absErr = std::fabs(static_cast<long double>(result) - ref);
            long double relErr = ref != 0 ? absErr / std::fabs(ref) : absErr;
            csv.row({nowIso8601(), std::to_string(n), mode, impl, std::to_string(threads), std::to_string(r - warmup),
                     r < warmup ? "1" : "0", fmtSeconds(initS), fmtSeconds(computeS), fmtDouble(result, 17),
                     fmtDouble(static_cast<double>(absErr), 6), fmtDouble(static_cast<double>(relErr), 6),
                     fmtDouble(peakMemoryMiB(), 6), note});
            if (r >= warmup)
                times.push_back(computeS);
        }
        QuickStats st = quickStats(times);
        std::printf("dot n=%zu %s impl=%s threads=%d | compute median %.6fs (min %.6f, max %.6f) | init %.3fs\n", n,
                    mode.c_str(), impl.c_str(), threads, st.median, st.min, st.max, initS);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}
