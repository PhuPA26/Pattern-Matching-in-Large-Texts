# Khai báo sử dụng AI

## Lịch sử

### 1
- Thời gian: 17/11/2026
- Người sử dụng: (điền tên)
- Công cụ/mô hình: ChatGPT
- Mục đích: Lập kế hoạch, phân chia công việc cho 3 thành viên, gợi ý thiết kế chương trình và cấu trúc thư mục cho Chủ đề 7.
- Prompt hoặc tóm tắt prompt: Dán đề bài, nêu chủ đề 7, yêu cầu lên kế hoạch, chia việc cho 3 người, gợi ý thiết kế và cấu trúc folder.
- Kết quả: Kế hoạch 5 tuần, thiết kế PCAM, giao diện hàm (mục 8), cấu trúc thư mục, danh sách test.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền). Ghi chú: ví dụ "ABABCABCABABABC", mẫu "ABC" trong kế hoạch ghi kết quả 2, 5, 11 là sai; đúng là 2, 5, 12 (đã sửa trong test).
- Kiểm chứng: (điền)
- Commit/issue liên quan: (điền)

### 2
- Thời gian: 05/12/2026
- Người sử dụng: (điền tên TV3)
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: Hỗ trợ phần việc của TV3: module đọc tệp, bộ kiểm thử, chương trình sinh dữ liệu, benchmark, script build/chạy/vẽ biểu đồ, README.
- Prompt hoặc tóm tắt prompt: "Mình là TV3, đã tải dữ liệu, làm tất cả những gì TV3 có thể làm hiện tại."
- Kết quả: `include/io`, `src/io`, `include/benchmark`, `src/benchmark`, `src/utils`, `src/stubs`, `tests/`, `scripts/*.ps1`, `scripts/plot_results.py`, `CMakeLists.txt`, `README.md`.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: Build không cảnh báo (`-Wall -Wextra`); 3 test qua. Thử cố ý cài bản song song thiếu overlap, `test_search_correctness` bắt được 141/765 kiểm tra sai. Benchmark đối chiếu đủ 3.036.819 vị trí của 15 mẫu trên `english200` với đáp án trong `data/ground_truth`. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: (điền)

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
Không có số liệu, biểu đồ hay log thực nghiệm nào do AI tạo ra; mọi số liệu trong báo cáo
đến từ `results/raw/*.csv` do chương trình ghi khi chạy trên máy ghi trong `results/environment.md`.
