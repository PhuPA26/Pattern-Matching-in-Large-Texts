# Khai báo sử dụng AI

## Lịch sử

### 1
- Thời gian: 17/11/2026
- Người sử dụng: Bùi Tiến Đạt
- Công cụ/mô hình: ChatGPT
- Mục đích: Lập kế hoạch, phân chia công việc cho 3 thành viên, gợi ý thiết kế chương trình và cấu trúc thư mục cho Chủ đề 7.
- Prompt hoặc tóm tắt prompt: Dán đề bài, nêu chủ đề 7, yêu cầu lên kế hoạch, chia việc cho 3 người, gợi ý thiết kế và cấu trúc folder.
- Kết quả: Kế hoạch 5 tuần, thiết kế PCAM, giao diện hàm (mục 8), cấu trúc thư mục, danh sách test.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền). Ghi chú: ví dụ "ABABCABCABABABC", mẫu "ABC" trong kế hoạch ghi kết quả 2, 5, 11 là sai; đúng là 2, 5, 12 (đã sửa trong test).
- Link: https://chatgpt.com/share/6afc746f-f93c-83ec-986c-9e08010c7d9d

### 2
- Thời gian: 05/12/2026
- Người sử dụng: Trần Văn Quyết
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: Hỗ trợ phần việc của TV3: module đọc tệp, bộ kiểm thử, chương trình sinh dữ liệu, benchmark, script build/chạy/vẽ biểu đồ, README.
- Prompt hoặc tóm tắt prompt: "Mình là TV3, đã tải dữ liệu, làm tất cả những gì TV3 có thể làm hiện tại."
- Kết quả: `include/io`, `src/io`, `include/benchmark`, `src/benchmark`, `src/utils`, `src/stubs`, `tests/`, `scripts/*.ps1`, `scripts/plot_results.py`, `CMakeLists.txt`, `README.md`.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: Build không cảnh báo (`-Wall -Wextra`); 3 test qua. Thử cố ý cài bản song song thiếu overlap, `test_search_correctness` bắt được 141/765 kiểm tra sai. Benchmark đối chiếu đủ 3.036.819 vị trí của 15 mẫu trên `english200` với đáp án trong `data/ground_truth`. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: bdcaef1, 11dea7b, f18c110, 6aad83d, d296268

### 3
- Thời gian: 15/12/2026
- Người sử dụng: Phạm Anh Phú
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
- Commit/issue liên quan: 5fc74ea, 0c0069f, 9142e34

### 4
- Thời gian: 20/12/2026
- Người sử dụng: Bùi Tiến Đạt
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.6)
- Link: https://claude.ai/share/c99b06f2-4915-4aa2-a5f8-9616b28c1239
- Mục đích, kết quả và phần đã sử dụng: (điền)

### 5
- Thời gian: 26/12/2026
- Người sử dụng: (điền tên)
- Công cụ/mô hình: Claude Code (điền mô hình)
- Mục đích: Soạn bản thảo báo cáo LaTeX.
- Prompt hoặc tóm tắt prompt: (điền)
- Kết quả: Bản thảo báo cáo trong `docs/bao-cao`, soạn từ mã nguồn, tài liệu và số liệu có sẵn của nhóm.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: Rà soát lại trong lần 6. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: a823fce

### 6
- Thời gian: 27/12/2026
- Người sử dụng: (điền tên)
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.6)
- Mục đích: Rà soát và sửa báo cáo theo yêu cầu đồ án.
- Prompt hoặc tóm tắt prompt: "Dựa vào file yêu cầu sửa lại báo cáo" (kèm tệp đề bài).
- Kết quả: Thêm bảng thời gian theo phạm vi, bảng độ phân tán và efficiency của tích vô hướng, thư viện và phiên bản, nguồn và giấy phép, bảng đối chiếu yêu cầu trong `docs/bao-cao`; cập nhật chương 4, 5 theo code ở a5ec1d8.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: Bảng số sinh bằng script từ `results/summary_*.csv`; build lại và chạy 4 chương trình kiểm thử, đều qua (74, 30446, 30, 2401 kiểm tra). (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: a823fce, 3c66091

### 7
- Thời gian: 27/12/2026
- Người sử dụng: Bùi Tiến Đạt
- Công cụ/mô hình: Claude Code (Claude Opus 5.6)
- Mục đích: Trình bày lại báo cáo LaTeX theo APA và một báo cáo mẫu; bổ sung nội dung theo yêu cầu đồ án, mã nguồn và slide.
- Prompt hoặc tóm tắt prompt: Gửi đề bài, một báo cáo mẫu và logo trường; yêu cầu sửa trình bày theo font của báo cáo mẫu, đặt logo ở trang bìa, xem mã nguồn và slide để trình bày đầy đủ những gì thầy yêu cầu, trình bày chuẩn APA, tài liệu tham khảo đầy đủ.
- Kết quả: Viết lại các tệp `.tex` trong `docs/bao-cao`; thêm `sinh_so_lieu.py` (sinh bảng và biểu đồ từ `results/**/summary_*.csv`), `tailieu.bib`, thư mục `hinh/`, `fonts/`; đưa số liệu máy Ultra 7 155H vào chương 6 và thêm so sánh hai máy. Sau đó, theo yêu cầu của nhóm: soạn bảng đóng góp của TV1, TV2 trong `CONTRIBUTIONS.md` từ lịch sử Git; điền kết quả vào `docs/race_condition.md` và mục 7 của `docs/bao_cao_TV2_PCAM.md`; cập nhật tệp này và phụ lục B.
- Phần đã sử dụng: (điền)
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: AI đối chiếu số trong lời văn với CSV, kiểm tra tài liệu tham khảo qua DOI hoặc trang gốc, build bản sao của commit 3c66091 bằng GCC 13.2.0 rồi chạy 4 chương trình kiểm thử (74, 30446, 30, 2401 kiểm tra, đều qua) và `run_race_mutants.ps1` (phát hiện 4/4; M2 bị tính là phát hiện do chạy quá 180 s). Không đo lại hiệu năng. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: (điền sau khi commit)

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
AI không tạo ra số liệu hay log thực nghiệm nào. Mọi số liệu hiệu năng trong báo cáo đến từ tệp CSV do
chương trình ghi khi chạy thật: `results/raw/*.csv` (máy trong `results/environment.md`) và
`results/ultra7-155h/raw/*.csv` (máy trong `results/ultra7-155h/environment.md`). AI có hỗ trợ viết
script tổng hợp số liệu và vẽ biểu đồ từ các tệp CSV đó.
