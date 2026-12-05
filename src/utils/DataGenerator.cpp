// pts_datagen — tạo dữ liệu thử nghiệm có thể tái lập. (TV3)
//
// 1) Cắt phần đầu của corpus thật để có nhiều kích thước đầu vào:
//      pts_datagen prefix --in data/corpora/english.200MB.txt --bytes 10M --out data/generated/english200.10MiB.txt
//    Đáp án vị trí của corpus gốc vẫn dùng được (benchmark tự bỏ các khớp vượt cuối tệp).
//
// 2) Sinh văn bản ngẫu nhiên với seed cố định, tùy chọn cấy mẫu định kỳ:
//      pts_datagen random --bytes 64M --alphabet 4 --seed 20261029 --out data/generated/random4.64MiB.txt
//      pts_datagen random --bytes 64M --alphabet 26 --plant ABCABD --every 4093 --out ...
//    Bảng chữ cái nhỏ (2–4 ký hiệu) tạo nhiều khớp chồng lấn; --every là số nguyên tố
//    để vị trí cấy không trùng nhịp với kích thước khối (lũy thừa của 2).

#include <cstdio>
#include <filesystem>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "benchmark/Benchmark.h"
#include "io/FileReader.h"

namespace
{

std::FILE* openForWrite(const std::string& path)
{
    auto p = std::filesystem::u8path(path);
    if (p.has_parent_path())
        std::filesystem::create_directories(p.parent_path());
#ifdef _WIN32
    std::FILE* f = _wfopen(p.wstring().c_str(), L"wb");
#else
    std::FILE* f = std::fopen(path.c_str(), "wb");
#endif
    if (!f)
        throw std::runtime_error("Không tạo được tệp: " + path);
    return f;
}

void writeAll(std::FILE* f, const char* data, size_t n, const std::string& path)
{
    if (std::fwrite(data, 1, n, f) != n)
        throw std::runtime_error("Lỗi ghi tệp: " + path);
}

void makePrefix(const std::string& in, uint64_t bytes, const std::string& out)
{
    FileRangeReader reader(in);
    if (bytes > reader.size())
        throw std::invalid_argument("--bytes lớn hơn kích thước tệp nguồn (" + std::to_string(reader.size()) + ")");
    std::FILE* f = openForWrite(out);
    std::vector<char> buf;
    const size_t piece = size_t(16) << 20;
    for (uint64_t off = 0; off < bytes; off += piece)
    {
        size_t want = static_cast<size_t>(std::min<uint64_t>(piece, bytes - off));
        reader.readAt(off, want, buf);
        writeAll(f, buf.data(), buf.size(), out);
    }
    std::fclose(f);
}

void makeRandom(uint64_t bytes, int alphabet, uint64_t seed, const std::string& plant, uint64_t every,
                const std::string& out)
{
    if (alphabet < 1 || alphabet > 26)
        throw std::invalid_argument("--alphabet phải trong khoảng 1..26");
    if (!plant.empty() && every < plant.size())
        throw std::invalid_argument("--every phải >= độ dài mẫu cấy");
    const std::string letters = alphabet == 4 ? "ACGT" : std::string("abcdefghijklmnopqrstuvwxyz").substr(0, alphabet);
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<int> pick(0, alphabet - 1);

    std::FILE* f = openForWrite(out);
    const size_t piece = size_t(1) << 20;
    std::vector<char> buf;
    for (uint64_t off = 0; off < bytes; off += piece)
    {
        size_t n = static_cast<size_t>(std::min<uint64_t>(piece, bytes - off));
        buf.resize(n);
        for (size_t i = 0; i < n; ++i)
            buf[i] = letters[static_cast<size_t>(pick(rng))];
        if (!plant.empty())
        {
            // Cấy mẫu tại mọi vị trí k*every nằm trong (hoặc bắt đầu trước) đoạn này.
            uint64_t first = off >= plant.size() ? (off - plant.size() + 1 + every - 1) / every * every : 0;
            for (uint64_t at = first; at < off + n; at += every)
                for (size_t j = 0; j < plant.size(); ++j)
                    if (at + j >= off && at + j < off + n && at + plant.size() <= bytes)
                        buf[static_cast<size_t>(at + j - off)] = plant[j];
        }
        writeAll(f, buf.data(), n, out);
    }
    std::fclose(f);
}

}  // namespace

int main(int argc, char** argv)
{
    try
    {
        if (argc < 2)
        {
            std::cout << "pts_datagen prefix --in PATH --bytes SIZE --out PATH\n"
                         "pts_datagen random --bytes SIZE --out PATH [--alphabet K=4] [--seed S=20261029]\n"
                         "                   [--plant TEXT --every N]\n";
            return 0;
        }
        const std::string cmd = argv[1];
        std::map<std::string, std::string> a;
        for (int i = 2; i + 1 < argc; i += 2)
            a[argv[i]] = argv[i + 1];
        auto get = [&](const std::string& k, const std::string& def) {
            auto it = a.find(k);
            return it == a.end() ? def : it->second;
        };
        const std::string out = get("--out", "");
        if (out.empty())
            throw std::invalid_argument("Thiếu --out");
        const uint64_t bytes = static_cast<uint64_t>(parseSize(get("--bytes", "0")));

        if (cmd == "prefix")
            makePrefix(get("--in", ""), bytes, out);
        else if (cmd == "random")
            makeRandom(bytes, static_cast<int>(parseSize(get("--alphabet", "4"))),
                       std::stoull(get("--seed", "20261029")), get("--plant", ""),
                       static_cast<uint64_t>(parseSize(get("--every", "4093"))), out);
        else
            throw std::invalid_argument("Lệnh không hợp lệ: " + cmd);
        std::cout << "Da tao " << out << " (" << getFileSize(out) << " byte)\n";
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Loi: " << e.what() << "\n";
        return 1;
    }
}
