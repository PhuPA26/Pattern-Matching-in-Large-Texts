#include "benchmark/Benchmark.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "io/FileReader.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

std::string compilerInfo()
{
#if defined(__clang__)
    return "Clang " __clang_version__;
#elif defined(__GNUC__)
    return "GCC " __VERSION__;
#elif defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_VER);
#else
    return "unknown";
#endif
}

std::string compileFlags()
{
#ifdef PTS_CXX_FLAGS
    return std::string(PTS_BUILD_TYPE) + " |" + PTS_CXX_FLAGS;
#else
    return "unknown";
#endif
}

std::string implementationOf(const std::string& unit)
{
    bool stub = false;
#ifdef PTS_STUB_KMPSEQUENTIAL
    if (unit == "KMPSequential") stub = true;
#endif
#ifdef PTS_STUB_KMPPARALLEL
    if (unit == "KMPParallel") stub = true;
#endif
#ifdef PTS_STUB_KMPSTREAMING
    if (unit == "KMPStreaming") stub = true;
#endif
#ifdef PTS_STUB_DOTPRODUCTSEQUENTIAL
    if (unit == "DotProductSequential") stub = true;
#endif
#ifdef PTS_STUB_DOTPRODUCTPARALLEL
    if (unit == "DotProductParallel") stub = true;
#endif
    return stub ? "stub" : "real";
}

double peakMemoryMiB()
{
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        return static_cast<double>(pmc.PeakWorkingSetSize) / (1024.0 * 1024.0);
    return -1;
#else
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0)
        return static_cast<double>(ru.ru_maxrss) / 1024.0;  // Linux: KiB
    return -1;
#endif
}

uint64_t hashPositions(const std::vector<size_t>& positions, uint64_t seed)
{
    uint64_t h = seed;
    auto mix = [&h](uint64_t v) {
        for (int b = 0; b < 8; ++b)
        {
            h ^= (v >> (8 * b)) & 0xff;
            h *= 1099511628211ULL;
        }
    };
    mix(positions.size());
    for (size_t p : positions)
        mix(static_cast<uint64_t>(p));
    return h;
}

std::string verifyAgainstTruth(const std::vector<size_t>& positions, const std::string& truthFile,
                               size_t patternLen, uint64_t fileBytes, std::string* detail)
{
    if (truthFile.empty() || !std::filesystem::exists(std::filesystem::u8path(truthFile)))
        return "na";
    std::vector<uint64_t> truth = readPositionsU64(truthFile);
    // Bản cắt đầu của corpus: bỏ các khớp vượt quá cuối tệp đang dùng.
    while (!truth.empty() && truth.back() + patternLen > fileBytes)
        truth.pop_back();

    if (truth.size() != positions.size())
    {
        if (detail)
            *detail = "số khớp " + std::to_string(positions.size()) + " != đáp án " +
                      std::to_string(truth.size());
        return "fail";
    }
    for (size_t i = 0; i < truth.size(); ++i)
    {
        if (truth[i] != positions[i])
        {
            if (detail)
                *detail = "khác tại phần tử " + std::to_string(i) + ": " +
                          std::to_string(positions[i]) + " != " + std::to_string(truth[i]);
            return "fail";
        }
    }
    return "ok";
}

QuickStats quickStats(std::vector<double> v)
{
    QuickStats s;
    if (v.empty())
        return s;
    std::sort(v.begin(), v.end());
    s.min = v.front();
    s.max = v.back();
    size_t n = v.size();
    s.median = (n % 2) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
    return s;
}

namespace
{
std::string csvEscape(const std::string& cell)
{
    if (cell.find_first_of(",\"\n\r") == std::string::npos)
        return cell;
    std::string out = "\"";
    for (char c : cell)
    {
        if (c == '"')
            out += '"';
        out += c;
    }
    return out + "\"";
}

std::string joinRow(const std::vector<std::string>& cells)
{
    std::string line;
    for (size_t i = 0; i < cells.size(); ++i)
        line += (i ? "," : "") + csvEscape(cells[i]);
    return line + "\n";
}
}  // namespace

CsvWriter::CsvWriter(const std::string& path, const std::vector<std::string>& header) : path_(path)
{
    auto p = std::filesystem::u8path(path);
    if (p.has_parent_path())
        std::filesystem::create_directories(p.parent_path());
    bool needHeader = !std::filesystem::exists(p) || std::filesystem::file_size(p) == 0;
    if (needHeader)
    {
        std::ofstream out(p, std::ios::binary);
        if (!out)
            throw std::runtime_error("Không tạo được tệp CSV: " + path);
        out << joinRow(header);
    }
}

void CsvWriter::row(const std::vector<std::string>& cells)
{
    std::ofstream out(std::filesystem::u8path(path_), std::ios::binary | std::ios::app);
    if (!out)
        throw std::runtime_error("Không ghi được tệp CSV: " + path_);
    out << joinRow(cells);
}

std::string fmtSeconds(double s)
{
    if (s < 0)
        return "";
    return fmtDouble(s, 9);
}

std::string fmtDouble(double v, int precision)
{
    std::ostringstream os;
    os << std::setprecision(precision) << v;
    return os.str();
}

std::string nowIso8601()
{
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &tm);
    return buf;
}

long long parseSize(const std::string& raw)
{
    std::string s;
    for (char c : raw)
        if (!std::isspace(static_cast<unsigned char>(c)))
            s += c;
    if (s.empty())
        throw std::invalid_argument("Giá trị kích thước rỗng");
    long long mult = 1;
    char last = static_cast<char>(std::toupper(static_cast<unsigned char>(s.back())));
    if (last == 'B')  // cho phép "64KB", "1MiB" kiểu viết thường gặp
    {
        s.pop_back();
        if (!s.empty() && (s.back() == 'i' || s.back() == 'I'))
            s.pop_back();
        last = s.empty() ? '0' : static_cast<char>(std::toupper(static_cast<unsigned char>(s.back())));
    }
    if (last == 'K') mult = 1LL << 10;
    else if (last == 'M') mult = 1LL << 20;
    else if (last == 'G') mult = 1LL << 30;
    if (mult != 1)
        s.pop_back();
    size_t used = 0;
    long long v = std::stoll(s, &used);
    if (used != s.size())
        throw std::invalid_argument("Kích thước không hợp lệ: " + raw);
    return v * mult;
}

std::vector<long long> parseList(const std::string& s)
{
    std::vector<long long> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ','))
        if (!item.empty())
            out.push_back(parseSize(item));
    return out;
}
