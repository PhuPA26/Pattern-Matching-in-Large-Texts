#pragma once

// Đo thời gian wall-clock bằng steady_clock (đơn điệu, không bị chỉnh giờ hệ thống).

#include <chrono>

class Timer
{
public:
    Timer() : start_(Clock::now()) {}

    void reset() { start_ = Clock::now(); }

    // Số giây kể từ lần tạo/reset gần nhất.
    double elapsed() const
    {
        return std::chrono::duration<double>(Clock::now() - start_).count();
    }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point start_;
};
