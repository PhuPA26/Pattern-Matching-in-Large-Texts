#pragma once

// Thời gian theo phạm vi (giây) mà một hàm tìm kiếm có thể tự báo cáo.
// Tham số này là TÙY CHỌN: nếu người cài đặt không điền, giá trị giữ < 0 và
// benchmark ghi ô trống vào CSV. Benchmark tự đo tổng thời gian ở bên ngoài.
struct SearchTimings
{
    double io = -1.0;          // đọc tệp (chỉ có nghĩa với bản streaming)
    double preprocess = -1.0;  // xây bảng LPS / automaton
    double search = -1.0;      // vòng tìm kiếm chính
    double merge = -1.0;       // gộp kết quả của các khối/luồng
};

// Cộng dồn khi một lần đo gồm nhiều mẫu. Giá trị < 0 nghĩa là "không báo cáo".
inline void accumulateTimings(SearchTimings& total, const SearchTimings& part)
{
    auto add = [](double& a, double b) {
        if (b < 0) return;
        a = (a < 0 ? 0.0 : a) + b;
    };
    add(total.io, part.io);
    add(total.preprocess, part.preprocess);
    add(total.search, part.search);
    add(total.merge, part.merge);
}
