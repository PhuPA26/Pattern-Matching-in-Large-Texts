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

### 3
- Thời gian: 15/12/2026
- Người sử dụng: (điền tên TV2)
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: Hỗ trợ phần việc của TV2: ghép code KMP song song có sẵn của TV2 vào cấu trúc repo, tích vô hướng song song, kiểm tra race condition, tài liệu PCAM/OpenMP.
- Prompt hoặc tóm tắt prompt: Đưa link repo và 2 file `KMP_Parallel.cpp`, `KMP_Streaming.cpp` (TV2 tự viết, chỉ trả về số lần xuất hiện), yêu cầu tìm phần trùng với repo và kết hợp lại; sau đó lần lượt yêu cầu làm tích vô hướng song song, kiểm tra race condition, phần báo cáo.
- Kết quả:
  - `src/search/KMPParallel.cpp`, `src/search/KMPStreaming.cpp`: giữ cách chia theo vị trí bắt đầu, overlap M − 1 và dừng sớm từ code của TV2; thay phần trùng bằng `buildLPS`, `kmpScan`, `FileRangeReader` của repo; đổi sang trả về danh sách vị trí theo header.
  - `include/search/KMPCore.h`: thêm điều kiện dừng sớm vào `kmpScan`.
  - `src/vector/DotProductParallel.cpp`.
  - `tests/test_race_condition.cpp`, `scripts/run_race_mutants.ps1`, thêm test vào `CMakeLists.txt`.
  - `docs/bao_cao_TV2_PCAM.md`, `docs/openmp_phan_hoach.md`, `docs/race_condition.md` (bảng số liệu để trống cho nhóm điền).
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: Khi phát triển, AI build bằng g++ trực tiếp (máy chưa có CMake) trên một máy khác máy thực nghiệm; `test_search_correctness`, `test_dot_product`, `test_race_condition` đều qua; 4/4 đột biến trong `run_race_mutants.ps1` bị phát hiện. Các kết quả này KHÔNG đưa vào báo cáo; nhóm chạy lại trên máy ghi trong `results/environment.md`. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: 5fc74ea, 0c0069f, (điền commit tài liệu)

### 4
- Thời gian: 27/12/2026
- Người sử dụng: (điền tên)
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.6)
- Mục đích: Rà soát và sửa báo cáo theo yêu cầu đồ án.
- Prompt hoặc tóm tắt prompt: "Dựa vào file yêu cầu sửa lại báo cáo" (kèm tệp đề bài).
- Kết quả: Thêm bảng thời gian theo phạm vi, bảng độ phân tán và efficiency của tích vô hướng, thư viện và phiên bản, nguồn và giấy phép, bảng đối chiếu yêu cầu trong `docs/bao-cao`; cập nhật chương 4, 5 theo code ở a5ec1d8.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: Bảng số sinh bằng script từ `results/summary_*.csv`; build lại và chạy 4 chương trình kiểm thử, đều qua (74, 30446, 30, 2401 kiểm tra). (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: (điền)

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
Không có số liệu, biểu đồ hay log thực nghiệm nào do AI tạo ra; mọi số liệu trong báo cáo
đến từ `results/raw/*.csv` do chương trình ghi khi chạy trên máy ghi trong `results/environment.md`.
