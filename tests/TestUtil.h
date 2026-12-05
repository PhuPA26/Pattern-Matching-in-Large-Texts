#pragma once

// Bộ kiểm thử tối giản, không cần thư viện ngoài.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace testutil
{

inline int& failures()
{
    static int n = 0;
    return n;
}

inline int& checks()
{
    static int n = 0;
    return n;
}

template <typename T>
std::string toString(const std::vector<T>& v, size_t limit = 12)
{
    std::ostringstream os;
    os << "[";
    for (size_t i = 0; i < v.size() && i < limit; ++i)
        os << (i ? ", " : "") << v[i];
    if (v.size() > limit)
        os << ", ... (" << v.size() << " phần tử)";
    os << "]";
    return os.str();
}

// Thư mục tạm riêng cho mỗi chương trình test, tự xóa khi kết thúc.
class TempDir
{
public:
    explicit TempDir(const std::string& tag)
    {
        std::random_device rd;
        path_ = std::filesystem::temp_directory_path() /
                ("pts_" + tag + "_" + std::to_string(rd()));
        std::filesystem::create_directories(path_);
    }
    ~TempDir()
    {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    std::string file(const std::string& name, const std::string& content) const
    {
        auto p = path_ / name;
        std::ofstream out(p, std::ios::binary);
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        return p.string();
    }
    std::string path(const std::string& name) const { return (path_ / name).string(); }
    std::string dirString() const { return path_.string(); }

private:
    std::filesystem::path path_;
};

inline int finish(const char* name)
{
    if (failures() == 0)
        std::cout << "[PASS] " << name << ": " << checks() << " kiểm tra\n";
    else
        std::cout << "[FAIL] " << name << ": " << failures() << "/" << checks() << " kiểm tra sai\n";
    return failures() == 0 ? 0 : 1;
}

}  // namespace testutil

#define CHECK(cond)                                                                   \
    do                                                                                \
    {                                                                                 \
        ++testutil::checks();                                                         \
        if (!(cond))                                                                  \
        {                                                                             \
            ++testutil::failures();                                                   \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK(" #cond ") sai\n";   \
        }                                                                             \
    } while (0)

#define CHECK_EQ(a, b)                                                                \
    do                                                                                \
    {                                                                                 \
        ++testutil::checks();                                                         \
        if (!((a) == (b)))                                                            \
        {                                                                             \
            ++testutil::failures();                                                   \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK_EQ(" #a ", " #b ") sai\n"; \
        }                                                                             \
    } while (0)

#define CHECK_THROWS(expr, ExType)                                                    \
    do                                                                                \
    {                                                                                 \
        ++testutil::checks();                                                         \
        bool thrown_ = false;                                                         \
        try                                                                           \
        {                                                                             \
            (void)(expr);                                                             \
        }                                                                             \
        catch (const ExType&)                                                         \
        {                                                                             \
            thrown_ = true;                                                           \
        }                                                                             \
        catch (...)                                                                   \
        {                                                                             \
        }                                                                             \
        if (!thrown_)                                                                 \
        {                                                                             \
            ++testutil::failures();                                                   \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " #expr " không ném " #ExType "\n"; \
        }                                                                             \
    } while (0)
