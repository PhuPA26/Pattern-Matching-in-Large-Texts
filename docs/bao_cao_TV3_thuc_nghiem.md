# Báo cáo thực nghiệm (TV3)

Mọi số trong báo cáo lấy từ `results/summary_search.csv` và `results/summary_dot.csv`.
Hai file này do `scripts/plot_results.py` tổng hợp từ số liệu thô
`results/raw/search_runs_20261220_194949.csv` và `results/raw/dot_runs_20261220_194949.csv`,
ghi khi chạy ngày 20/12/2026 trên máy mô tả trong [results/environment.md](../results/environment.md).

## 1. Môi trường

| Mục | Giá trị |
|---|---|
| CPU | Intel Core i5-12450HX: 8 lõi (4 P-core có Hyper-Threading + 4 E-core), 12 luồng logic |
| Cache | L2 7 MiB, L3 12 MiB |
| RAM | 11,7 GiB, 1 thanh DDR5-4800 (một kênh, băng thông lý thuyết 38,4 GB/s) |
| OS | Windows 11 Home 64-bit, build 26300, chế độ nguồn Balanced |
| Ổ đĩa | SSD NVMe Micron 512 GB |
| Compiler | MinGW-w64 GCC 13.2.0 (ucrt), `-O3 -DNDEBUG -march=native -fopenmp`, OpenMP 4.5 |

**Về compiler.** Không dùng được MinGW-w64 GCC 12.1 (msvcrt) có sẵn trên máy. Bản này có libgomp
lỗi: chương trình crash `0xc0000374` mỗi khi giảm số luồng giữa hai vùng song song. Lỗi tái hiện
được bằng một chương trình 5 dòng không dính code đồ án. `scripts/build.ps1` tự kiểm tra lỗi này sau
khi build.

## 2. Phương pháp đo

- **Dữ liệu** (`data/benchmark_manifest.json`):
  - `english200`: văn bản tiếng Anh, 200 MiB. Dùng cho ma trận đầy đủ, cắt đầu tệp thành 4 kích thước 1, 10, 50, 200 MiB.
  - `dna200`: chuỗi DNA, bảng chữ cái 4 ký tự.
  - `sources200`: mã nguồn.
  - `enwik9`: XML Wikipedia, 954 MiB. Đây là bộ dữ liệu lớn.
- **Mẫu:** mặc định 1 mẫu (mẫu đầu của `data/patterns/<dataset>.hex.txt`). Ngoài ra có một lượt 10 mẫu trên `english200`.
- **Ma trận cấu hình** cho `english200`:
  - 4 kích thước tệp.
  - Chế độ `seq`, và `par`, `stream` với $p \in \{1,2,4,8,12\}$ luồng, $C \in \{64\text{K}, 256\text{K}, 1\text{M}, 4\text{M}\}$.
  - Tổng cộng 164 cấu hình.
  - Các dataset còn lại dùng $C = 1\,\text{MiB}$; riêng `enwik9` thêm $C = 4\,\text{MiB}$.
  - Tổng toàn bộ: **218 cấu hình**.
- **Cách chạy mỗi cấu hình:** một tiến trình riêng, 1 lượt khởi động và 5 lượt đo. Bảng dưới đây ghi **median**; độ phân tán (IQR, độ lệch chuẩn) nằm trong `summary_search.csv`.
- **Kiểm chứng tính đúng:**
  - Lượt khởi động của **cả 218 cấu hình** được đối chiếu với đáp án trong `data/ground_truth/positions/`, kết quả `verified=ok`.
  - **1.090 lượt đo** cho hash kết quả trùng với lượt khởi động (`same_as_run0`).
  - Không cấu hình nào sai.
- **Phạm vi thời gian:**
  - `io`: đọc tệp vào RAM.
  - `search`: tìm kiếm, gồm cả LPS và bước gộp.
  - `total`: `io` + `search`. Với `stream`, đọc và tìm đan xen nên chỉ có `total`.
  - Speedup chỉ so cùng phạm vi:
$$S_p = \frac{T_{\text{seq}}}{T_p}, \qquad E_p = \frac{S_p}{p}$$
- **Cache nóng:** các lượt lặp đọc tệp từ page cache của Windows, nên **không phải** phép đo đọc đĩa lạnh.

## 3. Kết quả KMP trên `english200` (200 MiB, 1 mẫu, $C = 1\,\text{MiB}$)

| $p$ | `par` search (s) | $S_p$ search | $E_p$ search | `par` total (s) | $S_p$ total | `stream` total (s) | $S_p$ total | RAM `par` / `stream` (MiB) |
|---|---|---|---|---|---|---|---|---|
| seq | 0,612 | 1 | 1 | 0,706 | 1 | — | — | 222 / — |
| 1 | 0,637 | 0,96 | 0,96 | 0,740 | 0,95 | 0,620 | 1,14 | 235 / 49 |
| 2 | 0,327 | 1,87 | 0,94 | 0,419 | 1,69 | 0,315 | 2,24 | 236 / 49 |
| 4 | 0,181 | 3,39 | 0,85 | 0,271 | 2,61 | 0,174 | 4,07 | 235 / 49 |
| 8 | 0,105 | 5,86 | 0,73 | 0,197 | 3,59 | 0,105 | 6,70 | 236 / 49 |
| 12 | 0,084 | **7,30** | 0,61 | 0,177 | 4,00 | 0,094 | **7,48** | 236 / 49 |

Biểu đồ: `results/charts/speedup_vs_threads_english200_p1.png`,
`efficiency_vs_threads_english200_p1.png`, `read_all_vs_stream_english200_p1.png`.

### 3.1. Định luật Amdahl: phần đọc tệp tuần tự giới hạn `par`

Bản `seq` mất $T_{\text{io}} = 0{,}088$ s để đọc tệp, trên tổng $T_{\text{total}} = 0{,}706$ s. Phần
không song song hóa được vì vậy là:
$$f = \frac{0{,}088}{0{,}706} \approx 0{,}124$$

`par` chỉ song song phần tìm kiếm, nên theo Amdahl:
$$S_{12} \le \frac{1}{f + (1-f)/12} \approx 5{,}1, \qquad S_\infty \le 1/f \approx 8{,}0$$

Số đo $S_{12}^{\text{total}} = 4{,}00$ nằm dưới giới hạn này. Nếu chỉ tính phần tìm kiếm thì
$S_{12} = 7{,}30$.

`stream` đưa cả việc đọc tệp vào vùng song song: mỗi luồng tự đọc khối của mình. Nhờ vậy $f \to 0$
và $S_{12}^{\text{total}} = 7{,}48$, tức là **nhanh hơn `par` 1,9 lần** ở cùng 12 luồng, đồng thời
dùng **ít RAM hơn 4,8 lần** (49 MiB so với 236 MiB).

### 3.2. CPU lai P-core/E-core

Hiệu suất phần tìm kiếm giảm dần khi tăng số luồng:

| Số luồng | Hiệu suất $E_p$ | Phần cứng thực sự dùng |
|---|---|---|
| 2 | 0,94 | P-core |
| 4 | 0,85 | P-core |
| 8 | 0,73 | thêm Hyper-Threading trên P-core hoặc E-core |
| 12 | 0,61 | cả E-core |

Từ 4 lên 8 luồng, phần tăng thêm đến từ Hyper-Threading trên P-core hoặc từ E-core, đều yếu hơn một
P-core thật.

`schedule(static)` chia số khối đều cho các luồng, nên luồng chạy trên E-core về đích muộn nhất và
quyết định thời gian của cả vùng song song. Với 12 luồng logic trên 8 lõi vật lý, $S = 7{,}3$ đã gần
mức tối đa mà phần cứng cho phép.

`par` với $p = 1$ chậm hơn `seq` khoảng 4%. Đây là chi phí mở vùng OpenMP, chia khối và quét thừa
$M-1$ byte ở mỗi ranh giới khối.

## 4. Ảnh hưởng kích thước khối $C$

`english200` 200 MiB, total median (s):

| $C$ | `par` 8 luồng | `par` 12 luồng | `stream` 8 luồng | `stream` 12 luồng |
|---|---|---|---|---|
| 64 KiB | 0,193 | 0,195 | 0,105 | **0,089** |
| 256 KiB | 0,194 | 0,180 | 0,105 | 0,092 |
| 1 MiB | 0,197 | 0,177 | 0,105 | 0,094 |
| 4 MiB | 0,203 | 0,180 | 0,117 | 0,107 |

- **Tệp lớn, khác biệt nhỏ (dưới 20%).** Khi $C = 4\,\text{MiB}$ thì chỉ có $K = 50$ khối. Chia cho 12
  luồng, luồng nặng nhất nhận $\lceil 50/12 \rceil = 5$ khối, trong khi trung bình chỉ là 4,17 khối, tức
  **mất cân bằng 20%**. Điều này khớp với việc `stream` chậm hơn khoảng 13–20% so với $C$ nhỏ.
- **Khối nhỏ phù hợp với `stream`.** Bộ đệm riêng của mỗi luồng nằm gọn trong cache, và cân bằng tải
  mịn hơn. Phần việc thừa do overlap là $(M-1)/C = 4/65536$, không đáng kể.
- **Tệp nhỏ thì $C$ quyết định có song song được hay không.** Xét tệp 1 MiB, `par` 12 luồng:

  | $C$ | Số khối $K$ | Speedup |
  |---|---|---|
  | 4 MiB | 1 | 0,99 (chỉ chạy được 1 luồng) |
  | 1 MiB | 1 | 1,05 |
  | 256 KiB | 4 | 2,19 |
  | 64 KiB | 16 | 2,72 |

  Phải có $K \ge p$ thì mới dùng hết các luồng.

Biểu đồ: `results/charts/time_vs_chunk_english200_p1.png`.

## 5. Ảnh hưởng kích thước dữ liệu

`english200`, 8 luồng, $C = 1\,\text{MiB}$, speedup total:

| Kích thước | `seq` total (s) | `par` | `stream` |
|---|---|---|---|
| 1 MiB | 0,0035 | 1,06 | 1,11 |
| 10 MiB | 0,0368 | 2,77 | 3,95 |
| 50 MiB | 0,177 | 3,27 | 5,63 |
| 200 MiB | 0,706 | 3,59 | 6,70 |

Với tệp 1 MiB, cả bài toán chỉ mất 3,5 ms. Chi phí cố định (tạo nhóm luồng, cấp phát, chỉ một khối)
chiếm phần lớn thời gian, nên song song không có lợi. Speedup tăng dần theo kích thước tệp: tệp càng
lớn, chi phí cố định càng nhỏ so với phần việc chia được.

Biểu đồ: `results/charts/time_vs_size_english200_p1.png`.

## 6. Đặc tính dữ liệu và số mẫu

12 luồng, $C = 1\,\text{MiB}$:

| Dataset | Số lần khớp | `seq` search (s) | $f = T_{\text{io}}/T_{\text{total}}$ | `par` $S$ search | `par` $S$ total | `stream` $S$ total | RAM `stream` (MiB) |
|---|---|---|---|---|---|---|---|
| english200, 1 mẫu | 1.885.635 | 0,612 | 0,12 | 7,30 | 4,00 | 7,48 | 49 |
| english200, 10 mẫu | 3.036.815 | 3,625 | 0,03 | 7,53 | 6,52 | 6,22 | 58 |
| dna200 | 142 | 0,841 | 0,09 | 7,61 | 4,47 | 7,11 | 18 |
| sources200 | 80.134 | 0,141 | 0,42 | 4,77 | 1,91 | 5,73 | 20 |
| enwik9 (954 MiB) | 243.426 | 1,393 | 0,28 | 10,77* | 3,18 | **10,72** | 21 |

- **sources200: mẫu hiếm, quét nhanh, đọc tệp chiếm ưu thế.** Phần tìm kiếm tuần tự chỉ mất 0,14 s,
  nên đọc tệp chiếm $f = 0{,}42$. Theo Amdahl, `par` không thể vượt $1/0{,}42 \approx 2{,}4$; đo được
  1,91. Trường hợp này cho thấy rõ nhất lợi ích của `stream`: 5,73 lần.
- **dna200: tìm kiếm chậm hơn english.** Bảng chữ cái chỉ có 4 ký tự nên khớp một phần rất thường
  xuyên, KMP lùi $j$ nhiều hơn, và nhánh rẽ khó dự đoán hơn. Mỗi byte vì vậy tốn nhiều tính toán hơn,
  và phần tìm kiếm song song hóa tốt ($S = 7{,}6$).
- **10 mẫu: nhiều tính toán hơn trên mỗi byte đọc vào.** Tỉ lệ $f$ giảm còn 0,03, nên `par` total đạt
  6,5. Ở chế độ này, `stream` đọc lại tệp cho từng mẫu, nên chậm hơn `par` một chút
  (6,22 so với 6,52).
- **enwik9 (954 MiB) trên máy 11,7 GiB RAM.**
  - `par`/`seq` phải giữ cả tệp trong RAM (964 MiB). Độ phân tán vì vậy lớn: IQR của total từ 0,15 đến
    0,39 s khi $p \le 4$.
  - Mốc `seq` (search 1,39 s) chậm hơn `par` $p=1$ (1,11 s). Do đó $S_{12} = 10{,}77$, lớn hơn cả $p$,
    là **ảo do mốc so sánh** (dấu * trong bảng). Nếu so với `par` $p=1$ thì
    $S_{12} = 1{,}112/0{,}129 \approx 8{,}6$.
  - `stream` không phải nạp 1 GB vào RAM, chỉ dùng 21 MiB, chạy ổn định (IQR 0,7 ms khi $p = 12$) và
    nhanh hơn `seq` **10,7 lần**.

## 7. Tích vô hướng (bài chung A1)

| $n$ | `seq` (ms) | $S_2$ | $S_4$ | $S_8$ | $S_{12}$ | GFLOP/s tốt nhất |
|---|---|---|---|---|---|---|
| $10^6$ | 0,88 | 1,19 | 1,30 | 1,19 | 1,65 | 3,8 |
| $10^7$ | 9,57 | 1,24 | 1,40 | 1,43 | 1,37 | 3,0 |
| $5\cdot10^7$ | 43,6 | 1,27 | 1,35 | 1,34 | 1,11 | 3,1 |

- **Bài toán bị giới hạn bởi băng thông bộ nhớ.** Mỗi phần tử cần đọc 16 byte (hai số `double`) để làm
  2 phép tính, tức cường độ số học chỉ $2/16 = 0{,}125$ FLOP/byte. Với $n = 5\cdot10^7$, bản 4 luồng
  đọc 800 MB trong 32,4 ms, tức khoảng **24,7 GB/s**. Con số này đã bằng 64% băng thông lý thuyết của
  một kênh DDR5-4800 (38,4 GB/s). Thêm luồng không làm RAM chạy nhanh hơn, nên speedup dừng ở mức
  khoảng 1,3–1,4.
- **Sai số:** sai số tương đối lớn nhất giữa bản song song và bản tuần tự là $3{,}6\cdot10^{-13}$. Hai
  bản lệch nhau vì phép cộng số thực không có tính kết hợp, nên đổi thứ tự cộng thì kết quả đổi.

Biểu đồ: `results/charts/dot_speedup_vs_threads.png`, `dot_time_vs_n.png`.

## 8. Kết luận

1. Cả ba phiên bản KMP trả về **đúng cùng một dãy vị trí** trên mọi cấu hình đã đo (218 cấu hình,
   đối chiếu đáp án), kể cả các lần khớp vắt qua ranh giới khối.
2. Nhanh nhất là `stream`: **7,5 lần** trên english200 và **10,7 lần** trên enwik9 1 GB, với 12 luồng.
   Bộ nhớ chỉ cỡ $O(p(C+M))$, tức 20–60 MiB, so với $O(N)$ của `par`.
3. `par` bị giới hạn bởi phần đọc tệp tuần tự đúng như định luật Amdahl dự đoán: total 4,0 lần, trong
   khi riêng phần tìm kiếm đạt 7,3 lần.
4. Kích thước khối tốt trên máy này là **64 KiB–1 MiB**. Điều kiện bắt buộc là $K = \lceil N/C \rceil \ge p$.
5. Tích vô hướng bị giới hạn bởi băng thông RAM, speedup không vượt quá 1,65.

## 9. Giới hạn của phép đo

- Đo trên một máy laptop, chế độ nguồn Balanced. Tình trạng cắm sạc/chạy pin do nhóm tự ghi vào
  `results/environment.md`.
- Cache nóng: không đo đọc đĩa lạnh.
- Windows tự xếp luồng lên P-core/E-core; chương trình không ghim luồng vào lõi cố định.
- Mỗi cấu hình chỉ có 5 lượt đo. enwik9 trên máy 11,7 GiB RAM có độ phân tán lớn với `par`/`seq`.
