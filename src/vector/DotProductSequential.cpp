// =============================================================================
// DotProductSequential.cpp - Tích vô hướng TUẦN TỰ, bài chung A1 (TV1).
// Cài đặt hàm đã khai báo trong include/vector/DotProduct.h:
//   double dotProductSequential(const std::vector<double>& A, const std::vector<double>& B);
// Khi file này tồn tại, CMake tự dùng nó thay cho src/stubs/DotProductSequentialStub.cpp.
// =============================================================================

#include "vector/DotProduct.h"   // khai báo hàm (đã có sẵn trong repo)

#include <stdexcept>             // std::invalid_argument

// A . B = A[0]*B[0] + A[1]*B[1] + ... + A[n-1]*B[n-1]
double dotProductSequential(const std::vector<double>& A, const std::vector<double>& B)
{
    if (A.size() != B.size())                                  // hai vector phải cùng kích thước
        throw std::invalid_argument("Hai vector khác kích thước");

    double sum = 0.0;                                          // vector rỗng -> trả về 0.0
    for (size_t i = 0; i < A.size(); ++i)                      // duyệt từng phần tử
        sum += A[i] * B[i];                                    // cộng dồn tích từng cặp
    return sum;
}