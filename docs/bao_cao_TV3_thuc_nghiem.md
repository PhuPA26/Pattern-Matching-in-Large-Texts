# Báo cáo thực nghiệm (TV3)

Số liệu chính (mục 3, 4, 5, 7) đo trên **một máy**: Intel Core Ultra 7 155H, cũng là máy dùng cho slide.
Số lấy từ `results/ultra7-155h/summary_search.csv` và `summary_dot.csv`, do `scripts/plot_results.py`
tổng hợp từ số liệu thô:

- KMP: `results/ultra7-155h/raw/search_runs_20261223_225002.csv` (đo ngày 23/12/2026).
- Tích vô hướng: `results/ultra7-155h/raw/dot_runs_20261222_004524.csv` (đo ngày 22/12/2026).

Riêng mục 6 (dữ liệu khác và nhiều mẫu) đo trên laptop i5-12450HX, vì máy chính chưa chạy các bộ này.
Không so trực tiếp số của mục 6 với các mục còn lại.

Lệnh tổng hợp lại:

```powershell
python scripts/plot_results.py --search "results/ultra7-155h/raw/search_runs_20261223_225002.csv" --dot "results/ultra7-155h/raw/dot_runs_*.csv" --out results/ultra7-155h
```

## 1. Môi trường

| Mục | Máy chính | Laptop (chỉ dùng ở mục 6) |
|---|---|---|
| CPU | Intel Core Ultra 7 155H: 16 lõi (6 P-core + 8 E-core + 2 LP E-core), 22 luồng logic | Intel Core i5-12450HX: 8 lõi (4 P-core + 4 E-core), 12 luồng logic |
| Cache | L2 18 MiB, L3 24 MiB | L2 7 MiB, L3 12 MiB |
| RAM | 31,7 GiB, 2 thanh, 7467 MT/s | 11,7 GiB, 1 thanh DDR5-4800 |
| OS | Windows 11 Home 64-bit, build 26300, chế độ nguồn Balanced | như máy chính |
| Ổ đĩa | SSD NVMe Samsung 1 TB | SSD NVMe Micron 512 GB |
| Compiler | MinGW-w64 GCC 15.1.0 (ucrt) | MinGW-w64 GCC 13.2.0 (ucrt) |
| Chi tiết | [results/ultra7-155h/environment.md](../results/ultra7-155h/environment.md) | [results/environment.md](../results/environment.md) |

Cả hai máy build với `-O3 -DNDEBUG -march=native -fopenmp`, OpenMP 4.5.

**Về compiler.** Không dùng được MinGW-w64 GCC 12.1 (msvcrt) có sẵn trên laptop. Bản này có libgomp
lỗi: chương trình crash `0xc0000374` mỗi khi giảm số luồng giữa hai vùng song song. Lỗi tái hiện
được bằng một chương trình 5 dòng không dính code đồ án. `scripts/build.ps1` tự kiểm tra lỗi này sau
khi build.

## 2. Phương pháp đo

- **Dữ liệu** (`data/benchmark_manifest.json`): `english200`, văn bản tiếng Anh 200 MiB, cắt đầu tệp thành
  4 kích thước 1, 10, 50, 200 MiB.
- **Mẫu:** 1 mẫu `" the "` ($M = 5$ byte), là mẫu đầu của `data/patterns/english200.hex.txt`.
- **Ma trận cấu hình:** 4 kích thước tệp; chế độ `seq`, và `par`, `stream` với $p \in \{1,2,4,8,12\}$ luồng,
  $C \in \{64\text{K}, 256\text{K}, 1\text{M}, 4\text{M}\}$. Tổng cộng **164 cấu hình**.
- **Cách chạy mỗi cấu hình:** một tiến trình riêng, 1 lượt khởi động và 5 lượt đo. Bảng dưới đây ghi **median**; độ phân tán (IQR, độ lệch chuẩn) nằm trong `summary_search.csv`.
- **Kiểm chứng tính đúng:**
  - **820 lượt đo** cho hash kết quả trùng với lượt khởi động (`same_as_run0`), và mọi chế độ, số luồng, cỡ khối
    cho cùng một hash ở mỗi kích thước tệp.
  - Lượt khởi động trên máy này không đối chiếu trực tiếp với tệp đáp án (`verified=na`). Bù lại, hash và số lần
    khớp ở cả 4 kích thước trùng với lần chạy trên laptop, lần đó đã đối chiếu với `data/ground_truth/positions/`
    (`verified=ok`).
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
| seq | 0,577 | 1 | 1 | 0,663 | 1 | — | — | 223 / — |
| 1 | 0,590 | 0,98 | 0,98 | 0,677 | 0,98 | 0,610 | 1,09 | 235 / 35 |
| 2 | 0,294 | 1,96 | 0,98 | 0,379 | 1,75 | 0,304 | 2,18 | 236 / 35 |
| 4 | 0,156 | 3,70 | 0,93 | 0,239 | 2,77 | 0,161 | 4,13 | 236 / 36 |
| 8 | 0,092 | 6,31 | 0,79 | 0,178 | 3,72 | 0,093 | 7,09 | 236 / 36 |
| 12 | 0,080 | **7,22** | 0,60 | 0,169 | 3,93 | 0,078 | **8,50** | 236 / 37 |

Biểu đồ trong `results/ultra7-155h/charts/`: `speedup_vs_threads_english200_p1.png`,
`efficiency_vs_threads_english200_p1.png`, `read_all_vs_stream_english200_p1.png`.

### 3.1. Định luật Amdahl: phần đọc tệp tuần tự giới hạn `par`

Bản `seq` mất $T_{\text{io}} = 0{,}082$ s để đọc tệp, trên tổng $T_{\text{total}} = 0{,}663$ s. Phần
không song song hóa được vì vậy là:
$$f = \frac{0{,}082}{0{,}663} \approx 0{,}12$$

`par` chỉ song song phần tìm kiếm, nên theo Amdahl:
$$S_{12} \le \frac{1}{f + (1-f)/12} \approx 5{,}1, \qquad S_\infty \le 1/f \approx 8{,}1$$

Số đo $S_{12}^{\text{total}} = 3{,}93$ nằm dưới giới hạn này. Nếu thay speedup tìm kiếm đo được
($S_{12} = 7{,}22$) vào công thức thì dự đoán là $1/(f + (1-f)/7{,}22) \approx 4{,}1$, sát với số đo.

`stream` đưa cả việc đọc tệp vào vùng song song: mỗi luồng tự đọc khối của mình. Nhờ vậy
$S_{12}^{\text{total}} = 8{,}50$, tức là **nhanh hơn `par` 2,2 lần** ở cùng 12 luồng, đồng thời
dùng **ít RAM hơn 6,5 lần** (37 MiB so với 236 MiB).

`stream` có $S_2 = 2{,}18 > 2$ vì mốc `seq` phải nạp cả tệp vào RAM, còn `stream` thì không: ngay với 1 luồng nó
đã nhanh hơn `seq` 1,09 lần. So với chính `stream` 1 luồng, speedup là 2,00; 3,80; 6,53; 7,82 ở 2, 4, 8, 12 luồng.

### 3.2. CPU lai P-core/E-core

Hiệu suất phần tìm kiếm giảm dần khi tăng số luồng: 0,98 (2 luồng), 0,93 (4), 0,79 (8), 0,60 (12).

Máy có 6 P-core. Khi vượt 6 luồng, phần tăng thêm phải đến từ E-core hoặc Hyper-Threading trên P-core, đều
yếu hơn một P-core riêng. `schedule(static)` chia số khối đều cho các luồng, nên luồng chạy trên lõi yếu về
đích muộn nhất và quyết định thời gian của cả vùng song song. Đây là cách giải thích hợp lý nhất cho việc $E_p$
giảm từ 8 luồng; nhóm chưa ghim luồng vào lõi để đo riêng từng loại lõi.

`par` với $p = 1$ chậm hơn `seq` khoảng 2% ở phần tìm kiếm. Đây là chi phí mở vùng OpenMP, chia khối và nối
kết quả. Bước nối $O(R)$ mất 3,5 ms ở 12 luồng, khoảng 4% thời gian tìm kiếm.

## 4. Ảnh hưởng kích thước khối $C$

`english200` 200 MiB, total median (s):

| $C$ | `par` 8 luồng | `par` 12 luồng | `stream` 8 luồng | `stream` 12 luồng |
|---|---|---|---|---|
| 64 KiB | 0,177 | 0,164 | 0,095 | 0,081 |
| 256 KiB | 0,182 | 0,159 | 0,094 | **0,076** |
| 1 MiB | 0,178 | 0,169 | 0,093 | 0,078 |
| 4 MiB | 0,181 | 0,174 | 0,104 | 0,089 |

- **Nhanh nhất là $C = 256\,\text{KiB}$**, `stream` 12 luồng: 8,69 lần so với `seq`. Chênh lệch với
  $C = 1\,\text{MiB}$ (8,50 lần) chỉ khoảng 2 ms, ngang độ phân tán của phép đo, nên hai cỡ này coi như tương đương.
- **Khối quá lớn làm lệch tải.** Khi $C = 4\,\text{MiB}$ thì chỉ có $K = 50$ khối. Chia cho 12 luồng, luồng nặng
  nhất nhận $\lceil 50/12 \rceil = 5$ khối, trong khi trung bình chỉ là 4,17 khối, tức **mất cân bằng 20%**.
  Điều này khớp với việc `stream` 12 luồng chậm hơn 14–16% so với $C = 256\,\text{KiB}$ và $1\,\text{MiB}$.
- **Khối quá nhỏ tốn nhiều lời gọi đọc.** $C = 64\,\text{KiB}$ cần 3.200 lần đọc thay vì 800 lần như
  $256\,\text{KiB}$, và `stream` 12 luồng chậm hơn khoảng 6%.
- **Tệp nhỏ thì $C$ quyết định có song song được hay không.** Speedup total với 12 luồng:

  | $C$ | Tệp 1 MiB: $K$ | `par` | `stream` | Tệp 10 MiB: $K$ | `par` | `stream` |
  |---|---|---|---|---|---|---|
  | 64 KiB | 16 | 2,33 | 2,33 | 160 | 3,38 | 4,87 |
  | 256 KiB | 4 | 2,23 | 2,48 | 40 | 3,37 | 5,16 |
  | 1 MiB | 1 | 0,95 | 0,95 | 10 | 3,53 | 5,24 |
  | 4 MiB | 1 | 0,95 | 0,95 | 3 | 1,86 | 2,18 |

  Chương trình dùng $\min(p, K)$ luồng, nên $K = 1$ thì chạy như một luồng. Phải có $K \ge p$ thì mới dùng
  hết các luồng.

Biểu đồ: `results/ultra7-155h/charts/time_vs_chunk_english200_p1.png`.

## 5. Ảnh hưởng kích thước dữ liệu

`english200`, $C = 1\,\text{MiB}$, speedup total:

| Kích thước | `seq` total (s) | `par` 8 luồng | `stream` 8 luồng | `par` 12 luồng | `stream` 12 luồng |
|---|---|---|---|---|---|
| 1 MiB | 0,0029 | 0,95 | 0,95 | 0,95 | 0,95 |
| 10 MiB | 0,0334 | 2,79 | 4,11 | 3,53 | 5,24 |
| 50 MiB | 0,168 | 3,44 | 6,18 | 3,88 | 7,27 |
| 200 MiB | 0,663 | 3,72 | 7,09 | 3,93 | 8,50 |

Với tệp 1 MiB và $C = 1\,\text{MiB}$ chỉ có một khối, nên không có gì để chia và bản song song chậm hơn khoảng 5%
do chi phí cố định. Giảm $C$ xuống 64–256 KiB thì tệp này vẫn đạt 2,2–2,5 lần (mục 4). Speedup tăng dần theo
kích thước tệp: tệp càng lớn, chi phí cố định càng nhỏ so với phần việc chia được.

Biểu đồ: `results/ultra7-155h/charts/time_vs_size_english200_p1.png`.

## 6. Đặc tính dữ liệu và số mẫu (đo trên laptop)

Mục này dùng số liệu ngày 20/12/2026 trên laptop i5-12450HX (`results/summary_search.csv`, 218 cấu hình, lượt khởi
động của cả 218 cấu hình đã đối chiếu đáp án, `verified=ok`). Các bộ dữ liệu: `dna200` (chuỗi DNA, bảng chữ cái 4 ký
tự), `sources200` (mã nguồn), `enwik9` (XML Wikipedia, 954 MiB), và `english200` với 10 mẫu.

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
| $10^6$ | 0,69 | 1,03 | 1,88 | 2,47 | 2,89 | 8,4 |
| $10^7$ | 6,88 | 1,59 | 1,49 | 1,99 | 2,31 | 6,7 |
| $5\cdot10^7$ | 34,4 | 1,52 | 2,18 | 2,79 | 3,18 | 9,3 |

- **Bài toán bị giới hạn bởi băng thông bộ nhớ.** Mỗi phần tử cần đọc 16 byte (hai số `double`) để làm
  2 phép tính, tức cường độ số học chỉ $2/16 = 0{,}125$ FLOP/byte. Với $n = 5\cdot10^7$, bản tuần tự đọc 800 MB trong
  34,4 ms (khoảng 23 GB/s), bản 12 luồng đọc trong 10,8 ms (khoảng **74 GB/s**). Mỗi luồng thêm vào cho ít lợi ích hơn
  hẳn so với KMP, vì các luồng dùng chung băng thông RAM.
- **So với KMP:** `par` 12 luồng quét văn bản ở khoảng 2,6 GB/s, thấp hơn nhiều so với 74 GB/s mà máy đọc được, nên KMP
  bị giới hạn bởi tính toán chứ không phải RAM.
- **Sai số:** sai số tương đối lớn nhất so với tổng tham chiếu là $3{,}6\cdot10^{-13}$. Bản song song và bản tuần tự
  lệch nhau vì phép cộng số thực không có tính kết hợp, nên đổi thứ tự cộng thì kết quả đổi.

Biểu đồ: `results/ultra7-155h/charts/dot_speedup_vs_threads.png`, `dot_time_vs_n.png`.

## 8. Kết luận

1. Cả ba phiên bản KMP trả về **đúng cùng một dãy vị trí** trên cả 164 cấu hình của máy chính, kể cả các lần khớp
   vắt qua ranh giới khối.
2. Nhanh nhất là `stream`: **8,69 lần** trên english200 200 MiB với 12 luồng, $C = 256\,\text{KiB}$.
   Bộ đệm chỉ cỡ $O(p(C+M))$; bộ nhớ đỉnh khoảng 37 MiB, so với 236 MiB của `par`.
3. `par` bị giới hạn bởi phần đọc tệp tuần tự đúng như định luật Amdahl dự đoán: total 3,93 lần, trong
   khi riêng phần tìm kiếm đạt 7,22 lần.
4. Kích thước khối tốt trên máy này là **256 KiB–1 MiB**. Muốn dùng hết luồng thì cần $K \ge p$.
5. Tích vô hướng bị giới hạn bởi băng thông RAM, speedup cao nhất 3,18 ở 12 luồng.

## 9. Giới hạn của phép đo

- **Hai lần đo trên cùng máy lệch nhau.** Lần đo ngày 22/12 (`search_runs_20261222_004457.csv`, chỉ có 200 MiB và
  $C = 1\,\text{MiB}$) cho `stream` 12 luồng 6,74 lần và `par` search 6,15 lần, thấp hơn lần 23/12 (8,50 và 7,22). Thời
  gian `seq` gần như bằng nhau (0,657 và 0,663 s), nên khác biệt nằm ở phần nhiều luồng, có thể do tải nền hoặc trạng
  thái nguồn. Báo cáo dùng lần 23/12 vì đó là lần duy nhất chạy đủ ma trận trong một phiên, và không gộp hai lần.
- Chế độ nguồn Balanced. Tình trạng cắm sạc/chạy pin do người chạy tự ghi vào `environment.md`.
- Cache nóng: không đo đọc đĩa lạnh.
- Windows tự xếp luồng lên P-core/E-core; chương trình không ghim luồng vào lõi cố định.
- Mỗi cấu hình chỉ có 5 lượt đo. Với tệp 1 MiB và 10 MiB, mỗi lượt chỉ vài mili giây nên độ phân tán tương đối lớn hơn.
- Máy chính mới đo một loại văn bản và một mẫu; kết luận cho dữ liệu khác dựa trên laptop (mục 6).
