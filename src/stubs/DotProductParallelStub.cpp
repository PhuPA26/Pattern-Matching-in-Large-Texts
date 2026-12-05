// STUB TẠM THỜI — thay bằng src/vector/DotProductParallel.cpp của TV2.
// Không song song; chỉ để benchmark/test build được trước.

#include "vector/DotProduct.h"

double dotProductParallel(const std::vector<double>& A, const std::vector<double>& B)
{
    return dotProductSequential(A, B);
}
