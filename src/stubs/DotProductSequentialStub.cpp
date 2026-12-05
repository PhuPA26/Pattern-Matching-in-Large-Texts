// STUB TẠM THỜI — thay bằng src/vector/DotProductSequential.cpp của TV1.

#include <stdexcept>

#include "vector/DotProduct.h"

double dotProductSequential(const std::vector<double>& A, const std::vector<double>& B)
{
    if (A.size() != B.size())
        throw std::invalid_argument("Hai vector khác kích thước");
    double sum = 0.0;
    for (size_t i = 0; i < A.size(); ++i)
        sum += A[i] * B[i];
    return sum;
}
