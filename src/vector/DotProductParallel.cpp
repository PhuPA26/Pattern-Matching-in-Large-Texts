// =============================================================================
// DotProductParallel.cpp - Tích vô hướng SONG SONG bằng OpenMP, bài chung A1 (TV2).
// Cài đặt hàm đã khai báo trong include/vector/DotProduct.h:
//   double dotProductParallel(const std::vector<double>& A, const std::vector<double>& B);
// Khi file này tồn tại, CMake tự dùng nó thay cho src/stubs/DotProductParallelStub.cpp.
// =============================================================================

#include "vector/DotProduct.h"  // khai báo hàm (đã có sẵn trong repo)

#include <omp.h>

#include <stdexcept>  // std::invalid_argument

// A . B = A[0]*B[0] + A[1]*B[1] + ... + A[n-1]*B[n-1]
//
// Phân hoạch: schedule(static) chia [0, n) thành các dải liên tiếp gần bằng nhau,
// mỗi luồng một dải -> mỗi luồng đọc một vùng nhớ liền mạch (tốt cho cache).
// Số luồng lấy từ omp_set_num_threads() của phía gọi (quy ước trong header),
// nên KHÔNG ghi num_threads ở đây.
//
// Tránh race condition: A, B chỉ được đọc; biến tổng `sum` được khai báo
// reduction(+:sum), nên mỗi luồng cộng vào bản sao riêng khởi tạo bằng 0, và
// OpenMP cộng các tổng riêng vào `sum` một lần khi kết thúc vòng lặp.
// Không dùng atomic/critical trong vòng lặp (sẽ tuần tự hóa phép cộng).
//
// Sai số: thứ tự cộng khác bản tuần tự nên kết quả có thể lệch vài bit cuối
// (phép cộng số thực không kết hợp). Với số nguyên nhỏ thì kết quả chính xác.
double dotProductParallel(const std::vector<double>& A, const std::vector<double>& B)
{
    if (A.size() != B.size())  // kiểm tra trước vùng song song: exception không được thoát khỏi vùng OpenMP
        throw std::invalid_argument("Hai vector khác kích thước");

    const long long n = static_cast<long long>(A.size());  // biến lặp có dấu: hợp với mọi phiên bản OpenMP
    const double* a = A.data();
    const double* b = B.data();
    double sum = 0.0;  // vector rỗng -> vòng lặp không chạy, trả về 0.0

#pragma omp parallel for schedule(static) reduction(+ : sum)
    for (long long i = 0; i < n; ++i)
        sum += a[i] * b[i];

    return sum;
}
