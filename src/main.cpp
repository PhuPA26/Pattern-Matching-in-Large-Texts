// pts_search — chương trình tìm kiếm cho người dùng (tích hợp: TV3).
//
//   pts_search --file data/fixtures/tiny.txt --pattern ABA
//   pts_search --file big.txt --pattern-hex 2074686520 --mode par --threads 8 --chunk 1M --print 20

#include <cstdio>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

#include <omp.h>

#include "benchmark/Benchmark.h"
#include "benchmark/Timer.h"
#include "io/FileReader.h"
#include "search/KMPParallel.h"
#include "search/KMPSequential.h"
#include "search/KMPStreaming.h"

int main(int argc, char** argv)
{
    std::map<std::string, std::string> args;
    for (int i = 1; i + 1 < argc; i += 2)
        args[argv[i]] = argv[i + 1];
    auto get = [&](const std::string& k, const std::string& def) {
        auto it = args.find(k);
        return it == args.end() ? def : it->second;
    };

    if (argc < 3 || argc % 2 == 0 || !args.count("--file") ||
        !(args.count("--pattern") || args.count("--pattern-hex")))
    {
        std::cout << "pts_search --file PATH (--pattern TEXT | --pattern-hex HEX)\n"
                     "           [--mode seq|par|stream] [--threads T] [--chunk SIZE] [--print N=10]\n";
        return argc == 1 ? 0 : 1;
    }

    try
    {
        const std::string file = get("--file", "");
        const std::string pattern =
            args.count("--pattern-hex") ? decodeHex(get("--pattern-hex", "")) : get("--pattern", "");
        const std::string mode = get("--mode", "seq");
        const int threads = static_cast<int>(parseSize(get("--threads", std::to_string(omp_get_max_threads()))));
        const long long chunkArg = parseSize(get("--chunk", "1M"));
        if (chunkArg < 1)  // kiểm tra trước khi đổi sang size_t: -1 sẽ thành số rất lớn
            throw std::invalid_argument("--chunk phải >= 1");
        const size_t chunk = static_cast<size_t>(chunkArg);
        const size_t print = static_cast<size_t>(parseSize(get("--print", "10")));

        Timer t;
        std::vector<size_t> pos;
        if (mode == "stream")
            pos = searchKMPStreaming(file, pattern, threads, chunk);
        else
        {
            std::vector<char> text = readAllFile(file);
            if (mode == "seq")
                pos = searchKMP(text, pattern);
            else if (mode == "par")
                pos = searchKMPParallel(text, pattern, threads, chunk);
            else
                throw std::invalid_argument("--mode phải là seq, par hoặc stream");
        }
        double elapsed = t.elapsed();

        std::cout << "So lan xuat hien: " << pos.size() << "\n";
        std::cout << "Vi tri (byte, tu 0):";
        for (size_t i = 0; i < pos.size() && i < print; ++i)
            std::cout << " " << pos[i];
        if (pos.size() > print)
            std::cout << " ...";
        std::cout << "\n";
        std::printf("Thoi gian: %.4f s (mode=%s, threads=%d, chunk=%zu)\n", elapsed, mode.c_str(),
                    mode == "seq" ? 1 : threads, chunk);
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}
