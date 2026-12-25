// pts_bench — đo một cấu hình tìm kiếm, ghi mỗi lần chạy thành một dòng CSV. (TV3)
//
// Mỗi tiến trình chỉ chạy MỘT cấu hình (mode/threads/chunk) để bộ nhớ đỉnh đo
// được là của riêng cấu hình đó. scripts/run_benchmark.ps1 lặp qua các cấu hình.
//
// Ví dụ:
//   pts_bench --file data/corpora/english.200MB.txt --dataset english200 ^
//             --patterns-file data/patterns/english200.hex.txt --num-patterns 1 ^
//             --truth-dir data/ground_truth/positions/english200 ^
//             --mode par --threads 4 --chunk 1M --repeat 5 --warmup 1 ^
//             --csv results/raw/search_runs.csv

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include <omp.h>

#include "benchmark/Benchmark.h"
#include "benchmark/Timer.h"
#include "io/FileReader.h"
#include "search/KMPParallel.h"
#include "search/KMPSequential.h"
#include "search/KMPStreaming.h"

namespace
{

void usage()
{
    std::cout <<
        "pts_bench --file PATH [--dataset ID]\n"
        "          (--patterns-file PATH [--num-patterns N] | --pattern TEXT | --pattern-hex HEX)\n"
        "          --mode seq|par|stream [--threads T] [--chunk SIZE]\n"
        "          [--repeat R=5] [--warmup W=1] [--csv PATH] [--truth-dir DIR] [--note TEXT]\n"
        "pts_bench --build-info\n"
        "SIZE nhận hậu tố K/M/G (lũy thừa 1024), ví dụ 64K, 1M.\n";
}

std::map<std::string, std::string> parseArgs(int argc, char** argv)
{
    std::map<std::string, std::string> args;
    for (int i = 1; i < argc; ++i)
    {
        std::string key = argv[i];
        if (key.rfind("--", 0) != 0)
            throw std::invalid_argument("Tham số không hợp lệ: " + key);
        key = key.substr(2);
        if (key == "build-info" || key == "help")
            args[key] = "1";
        else if (i + 1 < argc)
            args[key] = argv[++i];
        else
            throw std::invalid_argument("Thiếu giá trị cho --" + key);
    }
    return args;
}

std::string get(const std::map<std::string, std::string>& a, const std::string& k, const std::string& def = "")
{
    auto it = a.find(k);
    return it == a.end() ? def : it->second;
}

char truthName[16];

std::string truthFileFor(const std::string& dir, size_t index)
{
    if (dir.empty())
        return "";
    std::snprintf(truthName, sizeof(truthName), "p%04zu.u64", index);
    return dir + "/" + truthName;
}

}  // namespace

int main(int argc, char** argv)
{
    try
    {
        auto args = parseArgs(argc, argv);
        if (args.count("help") || argc == 1)
        {
            usage();
            return 0;
        }
        if (args.count("build-info"))
        {
            std::cout << "compiler=" << compilerInfo() << "\n"
                      << "flags=" << compileFlags() << "\n"
                      << "openmp=" << _OPENMP << "\n"
                      << "omp_max_threads=" << omp_get_max_threads() << "\n"
                      << "omp_num_procs=" << omp_get_num_procs() << "\n";
            for (const char* u : {"KMPSequential", "KMPParallel", "KMPStreaming", "DotProductSequential",
                                  "DotProductParallel"})
                std::cout << "impl." << u << "=" << implementationOf(u) << "\n";
            return 0;
        }

        const std::string file = get(args, "file");
        if (file.empty())
            throw std::invalid_argument("Thiếu --file");
        const std::string mode = get(args, "mode", "seq");
        if (mode != "seq" && mode != "par" && mode != "stream")
            throw std::invalid_argument("--mode phải là seq, par hoặc stream");
        const std::string dataset =
            get(args, "dataset", std::filesystem::u8path(file).stem().u8string());

        // Mẫu tìm kiếm
        std::vector<std::string> patterns;
        if (args.count("patterns-file"))
            patterns = readPatternsHex(get(args, "patterns-file"),
                                       static_cast<size_t>(parseSize(get(args, "num-patterns", "1"))));
        else if (args.count("pattern-hex"))
            patterns.push_back(decodeHex(get(args, "pattern-hex")));
        else if (args.count("pattern"))
            patterns.push_back(get(args, "pattern"));
        if (patterns.empty())
            throw std::invalid_argument("Cần --patterns-file, --pattern hoặc --pattern-hex");
        size_t maxLen = 0;
        for (auto& p : patterns)
            maxLen = std::max(maxLen, p.size());

        int threads = static_cast<int>(parseSize(get(args, "threads", "1")));
        const long long chunkArg = parseSize(get(args, "chunk", "1M"));
        if (chunkArg < 1)  // kiểm tra trước khi đổi sang size_t: -1 sẽ thành số rất lớn
            throw std::invalid_argument("--chunk phải >= 1");
        size_t chunk = static_cast<size_t>(chunkArg);
        if (mode == "seq")
        {
            threads = 1;
            chunk = 0;
        }
        const int repeat = static_cast<int>(parseSize(get(args, "repeat", "5")));
        const int warmup = static_cast<int>(parseSize(get(args, "warmup", "1")));
        const std::string csvPath = get(args, "csv", "results/raw/search_runs.csv");
        const std::string truthDir = get(args, "truth-dir");
        const std::string note = get(args, "note");

        const std::string unit = mode == "seq" ? "KMPSequential" : mode == "par" ? "KMPParallel" : "KMPStreaming";
        const std::string impl = implementationOf(unit);
        if (impl == "stub")
            std::cerr << "CANH BAO: " << unit << " dang la STUB — so lieu nay KHONG duoc dua vao bao cao.\n";

        const uint64_t fileBytes = getFileSize(file);
        omp_set_num_threads(threads);

        CsvWriter csv(csvPath, {"timestamp", "dataset", "file", "file_bytes", "mode", "impl", "threads",
                                "chunk_bytes", "num_patterns", "max_pattern_len", "run", "warmup",
                                "io_s", "search_s", "total_s", "impl_io_s", "impl_preprocess_s",
                                "impl_search_s", "impl_merge_s", "matches", "results_hash", "verified",
                                "verified_patterns", "peak_mem_mib", "note"});

        std::vector<uint64_t> firstHashes;
        std::vector<double> totals;
        const int runs = warmup + repeat;
        for (int r = 0; r < runs; ++r)
        {
            const bool isWarmup = r < warmup;
            std::vector<std::vector<size_t>> results(patterns.size());
            SearchTimings implTimes;
            double ioS = -1, searchS = -1;

            Timer total;
            if (mode == "stream")
            {
                for (size_t i = 0; i < patterns.size(); ++i)
                {
                    SearchTimings t;
                    results[i] = searchKMPStreaming(file, patterns[i], threads, chunk, &t);
                    accumulateTimings(implTimes, t);
                }
                searchS = total.elapsed();
            }
            else
            {
                Timer io;
                std::vector<char> text = readAllFile(file);
                ioS = io.elapsed();
                Timer s;
                for (size_t i = 0; i < patterns.size(); ++i)
                {
                    SearchTimings t;
                    results[i] = mode == "seq" ? searchKMP(text, patterns[i], &t)
                                               : searchKMPParallel(text, patterns[i], threads, chunk, &t);
                    accumulateTimings(implTimes, t);
                }
                searchS = s.elapsed();
            }
            const double totalS = total.elapsed();

            // ---- Ngoài vùng đo: kiểm tra kết quả ----
            size_t matches = 0;
            uint64_t combined = 1469598103934665603ULL;
            std::vector<uint64_t> hashes(patterns.size());
            for (size_t i = 0; i < patterns.size(); ++i)
            {
                matches += results[i].size();
                hashes[i] = hashPositions(results[i]);
                combined = hashPositions(results[i], combined);
            }

            std::string verified = "na";
            size_t verifiedCount = 0;
            if (r == 0)
            {
                bool anyFail = false;
                for (size_t i = 0; i < patterns.size(); ++i)
                {
                    std::string detail;
                    std::string v = verifyAgainstTruth(results[i], truthFileFor(truthDir, i), patterns[i].size(),
                                                       fileBytes, &detail);
                    if (v == "ok")
                        ++verifiedCount;
                    if (v == "fail")
                    {
                        anyFail = true;
                        std::cerr << "SAI KET QUA: mau p" << i << ": " << detail << "\n";
                    }
                }
                verified = anyFail ? "fail" : (verifiedCount > 0 ? "ok" : "na");
                firstHashes = hashes;
            }
            else
            {
                verified = hashes == firstHashes ? "same_as_run0" : "inconsistent";
                if (verified == "inconsistent")
                    std::cerr << "KHONG NHAT QUAN: lan chay " << r << " khac lan chay 0\n";
            }

            char hashHex[17];
            std::snprintf(hashHex, sizeof(hashHex), "%016llx", static_cast<unsigned long long>(combined));
            csv.row({nowIso8601(), dataset, file, std::to_string(fileBytes), mode, impl, std::to_string(threads),
                     std::to_string(chunk), std::to_string(patterns.size()), std::to_string(maxLen),
                     std::to_string(r - warmup), isWarmup ? "1" : "0", fmtSeconds(ioS), fmtSeconds(searchS),
                     fmtSeconds(totalS), fmtSeconds(implTimes.io), fmtSeconds(implTimes.preprocess),
                     fmtSeconds(implTimes.search), fmtSeconds(implTimes.merge), std::to_string(matches), hashHex,
                     verified, std::to_string(verifiedCount), fmtDouble(peakMemoryMiB(), 6), note});

            if (!isWarmup)
                totals.push_back(totalS);
            if (verified == "fail" || verified == "inconsistent")
                return 2;
        }

        QuickStats st = quickStats(totals);
        double mib = static_cast<double>(fileBytes) / (1024.0 * 1024.0);
        std::printf("%s %s impl=%s threads=%d chunk=%zu patterns=%zu | total median %.4fs (min %.4f, max %.4f) | "
                    "%.1f MiB/s/pattern\n",
                    dataset.c_str(), mode.c_str(), impl.c_str(), threads, chunk, patterns.size(), st.median, st.min,
                    st.max, st.median > 0 ? mib * static_cast<double>(patterns.size()) / st.median : 0.0);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Loi: " << e.what() << "\n";
        usage();
        return 1;
    }
}
