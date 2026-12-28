# Khai báo sử dụng AI

## Lịch sử

### 1
- Thời gian: 17/11/2026
- Người sử dụng: Bùi Tiến Đạt
- Công cụ/mô hình: ChatGPT
- Mục đích: Lập kế hoạch, phân chia công việc cho 3 thành viên, gợi ý thiết kế chương trình và cấu trúc thư mục cho Chủ đề 7.
- Prompt hoặc tóm tắt prompt: Dán đề bài, nêu chủ đề 7, yêu cầu lên kế hoạch, chia việc cho 3 người, gợi ý thiết kế và cấu trúc folder.
- Kết quả: Kế hoạch 5 tuần, thiết kế PCAM, giao diện hàm (mục 8), cấu trúc thư mục, danh sách test.
- Chỉnh sửa của nhóm: (điền). Ghi chú: ví dụ "ABABCABCABABABC", mẫu "ABC" trong kế hoạch ghi kết quả 2, 5, 11 là sai; đúng là 2, 5, 12 (đã sửa trong test).
- Link: https://chatgpt.com/share/6afc746f-f93c-83ec-986c-9e08010c7d9d

### 2
- Thời gian: 05/12/2026
- Người sử dụng: Trần Văn Quyết
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Kết quả:
  Bộ dữ liệu và script kiểm tra dữ liệu trong `data/` (`manifest`, `patterns`, `ground_truth`, `fixtures`, `metadata`), `scripts/{download_datasets,prepare_benchmarks,verify_datasets}.py`, `.gitattributes`, `.gitignore` (`7cfecdb`, `d5c268f` — giữ nguyên byte CRLF của `data/fixtures/tiny.txt`).
- Link: https://claude.ai/share/f5641e63-933e-4102-b226-80e2cd4e5546
- Mục đích và phần đã sử dụng: Tìm kiếm dữ liệu phù hợp với bài toán, cấu trúc repo giai đoạn đầu

### 3
- Thời gian: 15/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: Rà soát và sửa lỗi hai chương trình KMP song song TV2 viết trước khi ghép vào repo (`KMP_Parallel.cpp`, `KMP_Streaming.cpp`).
- Prompt hoặc tóm tắt prompt: "Kiểm tra cho tôi code KMP Parallel xem có lỗi gì không", "Sửa 2 lỗi chính", "Sửa tiếp 4 lỗi nhỏ"; yêu cầu không cố định phần overlap mà dừng sớm khi không còn khớp dở; "Kiểm tra code KMP_Streaming xem có lỗi gì không"; yêu cầu chia file thành các chunk, nạp vào buffer riêng của từng thread, hai thread không đọc dữ liệu của nhau; sinh tệp thử 10 triệu ký tự.
- Kết quả:
  - `KMP_Parallel.cpp`: sửa công thức `chunkSize` (bỏ sót phần cuối văn bản), bỏ ký tự xuống dòng ở cuối mẫu, đổi `int` sang `long long`, thay `atomic` bằng `reduction`, lấy số luồng theo máy, thêm điều kiện dừng sớm `i - j < end`.
  - `KMP_Streaming.cpp`: AI viết lại phần đọc để không nạp cả tệp vào RAM (mỗi luồng một `ifstream` và một buffer 4 MB, giữ trạng thái `j` qua các lần nạp), thêm lời gọi hàm đếm và in kết quả, báo lỗi khi đọc thiếu.
- Phần đã sử dụng: Cả hai chương trình sau khi sửa, làm đầu vào cho lần 4. Cách chia theo vị trí bắt đầu, overlap M − 1 là của TV2; dừng sớm và buffer riêng từng luồng do TV2 nêu yêu cầu, AI cài đặt.
- Chỉnh sửa của nhóm: (điền)
- Kiểm chứng: AI build với `-Wall -Wextra`, không cảnh báo; `KMP_Streaming` đúng 78/78 lần chạy (26 bộ thử, buffer 4 MB, 7 byte và 1 byte), có so với cách đếm bằng `IndexOf`; cả hai chương trình ra 9817 trên tệp 10 triệu ký tự, khớp đáp án đếm riêng. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: Hai tệp này không nằm trong repo; bản đã ghép là 5fc74ea.

### 4
- Thời gian: 15/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Opus 5.5)
- Mục đích: Hỗ trợ phần việc của TV2: ghép code KMP song song có sẵn của TV2 vào cấu trúc repo, tích vô hướng song song, kiểm tra race condition, tài liệu PCAM/OpenMP.
- Prompt hoặc tóm tắt prompt: Đưa link repo và 2 file `KMP_Parallel.cpp`, `KMP_Streaming.cpp` (TV2 viết, đã rà soát và sửa bằng AI ở lần 3; chỉ trả về số lần xuất hiện), yêu cầu tìm phần trùng với repo và kết hợp lại; sau đó lần lượt yêu cầu làm tích vô hướng song song, kiểm tra race condition, phần báo cáo.
- Kết quả:
  - `src/search/KMPParallel.cpp`, `src/search/KMPStreaming.cpp`: giữ cách chia theo vị trí bắt đầu, overlap M − 1 và dừng sớm từ code của TV2; thay phần trùng bằng `buildLPS`, `kmpScan`, `FileRangeReader` của repo; đổi sang trả về danh sách vị trí theo header.
  - `include/search/KMPCore.h`: thêm điều kiện dừng sớm vào `kmpScan`.
  - `src/vector/DotProductParallel.cpp`.
  - `tests/test_race_condition.cpp`, `scripts/run_race_mutants.ps1`, thêm test vào `CMakeLists.txt`.
  - `docs/bao_cao_TV2_PCAM.md`, `docs/openmp_phan_hoach.md`, `docs/race_condition.md` (bảng số liệu để trống cho nhóm điền).
- Phần đã sử dụng: Toàn bộ các tệp trên, đã commit vào repo.
- Chỉnh sửa của nhóm: TV1 sửa tràn số khi tính `numChunks` trong `KMPParallel.cpp` (e48e4e8); TV2 bổ sung xử lý exception và test ở lần 7; bảng số liệu trong tài liệu được điền ở lần 11.
- Kiểm chứng: Khi phát triển, AI build bằng g++ trực tiếp (máy chưa có CMake) trên một máy khác máy thực nghiệm; `test_search_correctness`, `test_dot_product`, `test_race_condition` đều qua; 4/4 đột biến trong `run_race_mutants.ps1` bị phát hiện. Các kết quả này KHÔNG đưa vào báo cáo; nhóm chạy lại trên máy ghi trong `results/environment.md`. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: 5fc74ea, 0c0069f, 9142e34

### 5
- Thời gian: 20/12/2026
- Người sử dụng: Bùi Tiến Đạt
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.6)
- Link: https://claude.ai/share/c99b06f2-4915-4aa2-a5f8-9616b28c1239
- Mục đích, kết quả và phần đã sử dụng: hỏi đáp mã nguồn phần KMP tuần tự

### 6
- Thời gian: 22/12/2026 và 23/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.5 ngày 22/12, Claude Sonnet 5.6 ngày 23/12)
- Mục đích: Build và chạy benchmark của nhóm trên máy Core Ultra 7 155H, đóng gói kết quả gửi TV3.
- Prompt hoặc tóm tắt prompt: Dán danh sách tệp kết quả cần gửi, yêu cầu đóng gói thành một file zip; "cài cmake", "tải english200 đi"; gửi ảnh lệnh benchmark và yêu cầu "Chạy lệnh này đi".
- Kết quả: AI cài CMake, tải `english200`, build, chạy `ctest` và các lệnh benchmark; thu được 3 tệp CSV, `environment.md`, `build_info.txt`, `ctest.txt`, `lenh_da_chay.txt`.
- Phần đã sử dụng: Các tệp trên, nay ở `results/ultra7-155h/`. AI chỉ chạy lệnh; số liệu do `pts_bench`, `pts_bench_dot` ghi khi chạy thật.
- Chỉnh sửa của nhóm: TV3 tổng hợp số liệu, vẽ biểu đồ và đưa lên repo.
- Kiểm chứng: SHA-256 của `english200` khớp manifest; 4/4 chương trình kiểm thử qua; ma trận ngày 23/12 gồm 164 cấu hình, 0 lỗi, cùng cỡ tệp thì cùng số khớp và hash. Ngày 25/12 so lại 164/164 cấu hình với đáp án độc lập, đều khớp (lần 7). (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: bf4a38a, dd5a310 (TV3 commit)

### 7
- Thời gian: 25/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Opus 5.6)
- Mục đích: Sửa các chỗ slide chưa khớp với mã nguồn và số liệu; bổ sung test; xử lý hai điểm yếu trong mã song song.
- Prompt hoặc tóm tắt prompt: "sửa các chỗ lệch trên slide"; "Thêm 6 đi", "thêm 3 luồng vào test luôn đi"; "so đáp án đi để xem slide đko"; "2 điểm yếu trong code là gì", "Sửa cả hai"; "sửa slide 10 rồi commit và đẩy lên github".
- Kết quả:
  - Slide 6 (cấu hình CPU máy đo), 8 (công thức `numChunks`), 10 (bảng an toàn luồng), 14 (ghi rõ cấu hình của độ phân tán).
  - `tests/test_search_correctness.cpp`: thêm C = 6, 3 luồng, ca `chunkSize` cực lớn và ca hết bộ nhớ.
  - `src/search/KMPParallel.cpp`: bắt exception trong vùng song song, ném lại ở luồng chính. `src/search/KMPStreaming.cpp`: tính `numChunks` không tràn số. `src/main.cpp`, `src/benchmark/BenchMain.cpp`: báo lỗi khi `--chunk` nhỏ hơn 1.
  - Cập nhật `docs/openmp_phan_hoach.md`, `docs/race_condition.md`.
- Phần đã sử dụng: Toàn bộ thay đổi trên.
- Chỉnh sửa của nhóm: TV2 chọn thêm C = 6 và 3 luồng vào test thay vì sửa slide 11, và giữ nguyên slide 11. (Bổ sung nếu có.)
- Kiểm chứng: Test mới chạy trên mã cũ bắt được cả hai điểm yếu, trên mã mới thì qua; 4/4 đột biến trong `run_race_mutants.ps1` bị phát hiện; 164/164 cấu hình trên máy Ultra 7 155H khớp đáp án tạo bằng Python, không dùng mã C++ của nhóm. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: ab624ea, a5ec1d8, 3745027

### 8
- Thời gian: 25/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Opus 5.6)
- Mục đích: Ôn tập, chuẩn bị vấn đáp.
- Prompt hoặc tóm tắt prompt: Yêu cầu đọc lại repo, tìm những điểm thầy có thể hỏi sâu, viết câu hỏi và cách trả lời.
- Kết quả: Tài liệu 56 câu hỏi và trả lời để tự ôn.
- Phần đã sử dụng: Chỉ dùng để ôn tập, không đưa vào mã nguồn, báo cáo hay slide.
- Kiểm chứng: AI đối chiếu với mã nguồn và CSV. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: Không có

### 9
- Thời gian: 26/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.6)
- Mục đích: Soạn bản thảo báo cáo LaTeX.
- Prompt hoặc tóm tắt prompt: "Lấy file text báo cáo kia lm khung viết cho tôi báo cáo môn TTSS" (kèm khung LaTeX một báo cáo môn khác của TV2); cung cấp MSSV, mã lớp; sửa trang bìa; "Báo cáo đang ngắn quá bổ sung vào đi".
- Kết quả: Bản thảo báo cáo trong `docs/bao-cao` (46 trang), do AI soạn từ mã nguồn, tài liệu và số liệu có sẵn của nhóm.
- Phần đã sử dụng: Bản thảo được dùng làm nền cho lần 10 và lần 11.
- Chỉnh sửa của nhóm: Rà soát, sửa ở lần 10; trình bày và viết lại ở lần 11. (Bổ sung nếu có.)
- Kiểm chứng: AI đối chiếu các bảng số liệu với CSV; build lại, 4/4 chương trình kiểm thử qua. Rà soát lại trong lần 10. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: a823fce

### 10
- Thời gian: 27/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Sonnet 5.6, sau đó Claude Opus 5.6)
- Mục đích: Rà soát và sửa báo cáo theo yêu cầu đồ án.
- Prompt hoặc tóm tắt prompt: "Dựa vào file yêu cầu sửa lại báo cáo" (kèm tệp đề bài); "sửa lỗi trình bày mục 3.7 và bảng 6.14"; yêu cầu cập nhật báo cáo theo mã mới.
- Kết quả: Thêm bảng thời gian theo phạm vi, bảng độ phân tán và efficiency của tích vô hướng, thư viện và phiên bản, nguồn và giấy phép, bảng đối chiếu yêu cầu trong `docs/bao-cao`; cập nhật chương 4, 5 theo code ở a5ec1d8; sửa lỗi trình bày.
- Phần đã sử dụng: Toàn bộ thay đổi trên, đã commit vào `docs/bao-cao`.
- Chỉnh sửa của nhóm: Trình bày và viết lại ở lần 11. (Bổ sung nếu có.)
- Kiểm chứng: Bảng số sinh bằng script từ `results/summary_*.csv`; build lại và chạy 4 chương trình kiểm thử, đều qua (74, 30446, 30, 2401 kiểm tra); 4/4 đột biến bị phát hiện. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: a823fce, 3c66091

### 11
- Thời gian: 27/12/2026
- Người sử dụng: Bùi Tiến Đạt
- Công cụ/mô hình: Claude Code (Claude Opus 5.6)
- Mục đích: Trình bày lại báo cáo LaTeX theo APA và một báo cáo mẫu; bổ sung nội dung theo yêu cầu đồ án, mã nguồn và slide.
- Prompt hoặc tóm tắt prompt: Gửi đề bài, một báo cáo mẫu và logo trường; yêu cầu sửa trình bày theo font của báo cáo mẫu, đặt logo ở trang bìa, xem mã nguồn và slide để trình bày đầy đủ những gì thầy yêu cầu, trình bày chuẩn APA, tài liệu tham khảo đầy đủ.
- Kết quả: Viết lại các tệp `.tex` trong `docs/bao-cao`; thêm `sinh_so_lieu.py` (sinh bảng và biểu đồ từ `results/**/summary_*.csv`), `tailieu.bib`, thư mục `hinh/`, `fonts/`; đưa số liệu máy Ultra 7 155H vào chương 6 và thêm so sánh hai máy. Sau đó, theo yêu cầu của nhóm: soạn bảng đóng góp của TV1, TV2 trong `CONTRIBUTIONS.md` từ lịch sử Git; điền kết quả vào `docs/race_condition.md` và mục 7 của `docs/bao_cao_TV2_PCAM.md`; cập nhật tệp này và phụ lục B.
- Kiểm chứng: AI đối chiếu số trong lời văn với CSV, kiểm tra tài liệu tham khảo qua DOI hoặc trang gốc, build bản sao của commit 3c66091 bằng GCC 13.2.0 rồi chạy 4 chương trình kiểm thử (74, 30446, 30, 2401 kiểm tra, đều qua) và `run_race_mutants.ps1` (phát hiện 4/4; M2 bị tính là phát hiện do chạy quá 180 s). Không đo lại hiệu năng. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: 7c63f48

### 12
- Thời gian: 28/12/2026
- Người sử dụng: Phạm Anh Phú
- Công cụ/mô hình: Claude Code (Claude Opus 5.6)
- Mục đích: Bổ sung khai báo sử dụng AI của TV2.
- Prompt hoặc tóm tắt prompt: Yêu cầu đọc phần khai báo AI của nhóm và thêm phần của TV2, trừ những lần dùng AI để giải thích slide; sau đó gộp với bản mới nhất trên GitHub và rà lại phụ lục B.
- Kết quả: Thêm lần 3, 6, 7, 8 và 12; sửa lần 4, 9, 10 trong tệp này; cập nhật phụ lục B của báo cáo.
- Phần đã sử dụng: Toàn bộ thay đổi trên.
- Chỉnh sửa của nhóm: (Bổ sung nếu có.)
- Kiểm chứng: AI đối chiếu với lịch sử trò chuyện Claude Code của TV2 và lịch sử Git. (Bổ sung phần nhóm tự kiểm tra.)
- Commit/issue liên quan: Commit cập nhật tệp này ngày 28/12/2026.

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
AI không tạo ra số liệu hay log thực nghiệm nào. Mọi số liệu hiệu năng trong báo cáo đến từ tệp CSV do
chương trình ghi khi chạy thật: `results/raw/*.csv` (máy trong `results/environment.md`) và
`results/ultra7-155h/raw/*.csv` (máy trong `results/ultra7-155h/environment.md`). AI có hỗ trợ viết
script tổng hợp số liệu và vẽ biểu đồ từ các tệp CSV đó.
