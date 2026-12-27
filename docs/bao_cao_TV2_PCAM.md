# Thiết kế song song theo PCAM và kỹ thuật song song hóa (phần TV2)

Phần này trình bày cách song song hóa ba hàm của TV2:

- `searchKMPParallel`: KMP song song trên văn bản đã nạp vào RAM (`src/search/KMPParallel.cpp`)
- `searchKMPStreaming`: KMP song song đọc tệp theo khối (`src/search/KMPStreaming.cpp`)
- `dotProductParallel`: tích vô hướng hai vector (`src/vector/DotProductParallel.cpp`)

Cả ba dùng OpenMP trên bộ nhớ chia sẻ. Thiết kế đi theo bốn bước PCAM của Foster:
Partitioning (phân hoạch), Communication (giao tiếp), Agglomeration (gộp nhóm),
Mapping (ánh xạ).

Ký hiệu dùng trong toàn bộ phần này:

| Ký hiệu | Ý nghĩa |
|---|---|
| T, N | Văn bản và độ dài văn bản (byte) |
| P, M | Mẫu và độ dài mẫu (byte) |
| p | Số luồng |
| C | `chunkSize`: số vị trí bắt đầu mỗi khối sở hữu |
| K | Số khối, K = ⌈(N − M + 1) / C⌉ |
| R | Số lần khớp tìm được |

---

## 1. Bài toán và khó khăn khi song song hóa KMP

Cần tìm mọi vị trí q, 0 ≤ q ≤ N − M, sao cho T[q .. q+M) = P. Kết quả phải tăng dần
và gồm cả các lần khớp chồng lấn (ví dụ `ABA` trong `ABABABA` cho 0, 2, 4). KMP tuần tự
chạy trong O(N + M): xây bảng LPS trong O(M), sau đó quét văn bản một lần mà không lùi.

Khó khăn: KMP giữ trạng thái j, là số ký tự đầu của mẫu đang khớp. Trạng thái tại
vị trí i phụ thuộc vào **toàn bộ** phần văn bản trước i. Đây là một chuỗi phụ thuộc
tuần tự, nên không thể chia văn bản thành nhiều đoạn rồi quét song song mà không sửa gì.

Cách giải quyết: mỗi khối **bắt đầu lại** KMP với j = 0, và quét thêm một phần chồng lấn
(overlap) đủ dài để không bỏ sót lần khớp nằm vắt qua ranh giới. Mục 2 và 3 trình bày
chi tiết cách làm này và chứng minh nó đúng.

---

## 2. PCAM cho KMP

### 2.1 Partitioning — phân hoạch

**Phân rã miền dữ liệu (domain decomposition) theo vị trí bắt đầu khớp.** Tác vụ nhỏ nhất
τ_q là "kiểm tra xem có lần khớp bắt đầu tại q không", với q = 0 .. N − M. Như vậy có
N − M + 1 tác vụ độc lập. Tác vụ τ_q cần đọc T[q .. q+M), nên các tác vụ cạnh nhau
đọc chung dữ liệu, nhưng **chỉ đọc**.

Lý do chọn phân hoạch theo vị trí bắt đầu mà không theo byte văn bản: một lần khớp phủ
M byte. Nếu chia theo byte, lần khớp nằm vắt qua ranh giới thuộc về hai phần, nên dễ bị
đếm hai lần hoặc bị bỏ sót. Khi chia theo vị trí bắt đầu, mỗi lần khớp có **đúng một chủ sở hữu**.

Phân rã theo chức năng (functional decomposition) không phù hợp vì chỉ có một chuỗi
xử lý duy nhất. Riêng bản đọc theo khối có thêm hai việc là đọc tệp và quét, nhưng hai
việc này được đặt **trong cùng một luồng** (xem mục 4), không tách thành pipeline.

### 2.2 Communication — giao tiếp

- **Giao tiếp cục bộ (dữ liệu biên/halo):** tác vụ τ_q đọc M − 1 byte của các vị trí
  sau nó. Trên bộ nhớ chia sẻ, việc này chỉ là đọc mảng `text` dùng chung, không phải
  gửi thông điệp và không cần đồng bộ vì không ai ghi. Với bản đọc theo khối, dữ liệu biên
  được **đọc lại từ tệp**, tốn thêm tối đa M − 1 byte mỗi khối.
- **Giao tiếp toàn cục:** chỉ có một lần ở cuối, khi gom kết quả của mọi luồng thành một
  danh sách (gather).
- Đặc điểm: giao tiếp **cục bộ, có cấu trúc, tĩnh** (biết trước khi chạy), và chỉ cần
  **một điểm đồng bộ** là barrier ở cuối vùng song song.

### 2.3 Agglomeration — gộp nhóm

Tác vụ τ_q quá nhỏ: nếu kiểm tra riêng từng vị trí thì mỗi tác vụ tốn O(M), tổng
cộng O(NM), tức là mất luôn ưu thế của KMP. Vì vậy ta **gộp C vị trí liên tiếp thành một
khối**. Khối c sở hữu các vị trí bắt đầu [L, R) với L = c·C, R = min(L + C, N − M + 1).
Trong một khối, KMP chạy tuần tự trên đoạn T[L .. E) với E = min(N, R + M − 1).

Chi phí của việc gộp nhóm:

- Mỗi khối quét tối đa C + M − 1 byte, nên tổng số byte phải quét
  W(C) ≤ (N − M + 1) + K·(M − 1).
  Tỉ lệ việc thừa so với bản tuần tự tối đa là (M − 1)/C. Ví dụ C = 1 MiB và M = 20
  thì tỉ lệ này nhỏ hơn 0,002%.
- **Dừng sớm** giảm thêm phần thừa này: KMP trong một khối dừng ngay khi đoạn đang
  khớp dở đã bắt đầu từ R trở đi (mục 3, bổ đề 3). Trên văn bản thực tế, đoạn khớp dở
  thường rất ngắn, nên phần overlap được quét thường ít hơn nhiều so với M − 1 byte.

Cách chọn C:

| C nhỏ | C lớn |
|---|---|
| Nhiều khối: tốn thêm chi phí chia việc, khởi động lại KMP, phần overlap và số lần đọc tệp | Ít khối: nếu K < p thì có luồng không có việc |
| Cân bằng tải tốt hơn | Bộ đệm bản đọc theo khối lớn hơn (C + M − 1 mỗi luồng) |

Mã đúng với **mọi C ≥ 1**, kể cả khi C < M (đã kiểm thử với C = 1). Tuy vậy, để chạy
nhanh nên chọn C sao cho K ≥ p và mỗi khối đủ lớn để chi phí cố định không đáng kể.
Benchmark của nhóm thử C = 64 KiB, 1 MiB và 4 MiB (mục 7).

### 2.4 Mapping — ánh xạ

Có K khối và p luồng. Mã dùng `#pragma omp for schedule(static)` (không ghi chunk_size).
Chuẩn OpenMP quy định cách này chia K khối thành p dải **liên tiếp**, gần bằng nhau, giao
cho các luồng **theo thứ tự số hiệu**: luồng 0 nhận các khối đầu, luồng 1 nhận dải tiếp theo, và cứ thế.

Lý do chọn ánh xạ tĩnh:

1. **Tải gần như đều:** chi phí KMP mỗi byte gần như không đổi (tối đa 2 phép so sánh
   mỗi byte, tính trung bình), nên các dải có cùng số byte thì tốn gần cùng thời gian.
2. **Thứ tự kết quả có sẵn:** mỗi luồng ghi vào vector riêng `parts[tid]`. Vì dải của luồng t
   nằm trước dải của luồng t+1, chỉ cần nối `parts[0], parts[1], …` là được dãy tăng dần,
   không cần sắp xếp R phần tử (tiết kiệm O(R log R)).
3. **Truy cập bộ nhớ liền mạch:** mỗi luồng quét một vùng văn bản liên tiếp, phù hợp với
   cơ chế đọc trước (prefetch) của bộ nhớ đệm.

Số luồng thực dùng là min(p, K): không tạo luồng không có việc.

Hạn chế: cả hai máy thực nghiệm đều dùng CPU lai: Core Ultra 7 155H (6 P-core, 8 E-core, 2 LP E-core; 22 luồng logic) và i5-12450HX (4 P-core, 4 E-core; 12 luồng logic).
Ánh xạ tĩnh chia việc **bằng nhau**, nên luồng chạy trên E-core (chậm hơn) sẽ về đích sau,
và thời gian chung bằng thời gian của luồng chậm nhất. `schedule(dynamic)` sẽ cân bằng tốt
hơn nhưng làm mất thứ tự kết quả: khi đó phải sắp xếp, hoặc lưu kết quả theo từng khối rồi
nối. Đây là một đánh đổi cần phân tích khi speedup không tuyến tính sau 4 luồng (mục 7).

---

## 3. Tính đúng của phân hoạch có overlap

Xét khối sở hữu [L, R), quét T[L .. E) với E = min(N, R + M − 1). Khối chỉ giữ các lần
khớp bắt đầu tại q < R.

**Bổ đề 1 — không bỏ sót.** Nếu có lần khớp tại q với L ≤ q < R thì T[q .. q+M) nằm trọn
trong T[L .. E).
*Chứng minh:* q + M ≤ (R − 1) + M < R + M − 1, và q + M ≤ N vì q ≤ N − M. Do đó
q + M ≤ E. KMP bắt đầu tại L với j = 0 tìm được mọi lần khớp nằm trọn trong đoạn được quét
(tính đúng của KMP tuần tự áp dụng cho chuỗi con T[L .. E)).

**Bổ đề 2 — không đếm trùng.** Các khối chia [0, N − M + 1) thành các đoạn rời nhau, và
mỗi khối chỉ giữ lần khớp có vị trí bắt đầu thuộc đoạn của nó. Vì vậy mỗi lần khớp được
ghi đúng một lần, bởi khối sở hữu vị trí bắt đầu của nó.

**Bổ đề 3 — dừng sớm an toàn.** Sau khi xử lý T[L .. i), KMP giữ bất biến: j là độ dài tiền
tố dài nhất của P đồng thời là hậu tố của T[L .. i) (và j < M sau khi đã xử lý một lần khớp).
Xét một lần khớp chưa hoàn thành, bắt đầu tại q với q + M > i:
- Nếu q < i thì T[q .. i) là tiền tố của P và là hậu tố của T[L .. i), nên i − q ≤ j,
  tức là q ≥ i − j.
- Nếu q ≥ i thì hiển nhiên q ≥ i − j.

Vậy mọi lần khớp tìm thấy từ đây về sau đều bắt đầu tại vị trí ≥ i − j. Khi i − j ≥ R,
không lần khớp nào sau đó thuộc khối này, nên dừng là an toàn. Đây là điều kiện
`if (i - j >= ownEnd) break;` trong `kmpScan` (include/search/KMPCore.h). Bản tuần tự truyền
ownEnd = N nên không bao giờ dừng sớm.

**Khớp chồng lấn.** Sau mỗi lần khớp, j được đặt về lps[M − 1] chứ không về 0, nên các lần
khớp chồng lấn vẫn được tìm thấy.

Từ ba bổ đề trên: kết quả của bản song song **bằng đúng** kết quả của KMP tuần tự, với
mọi C ≥ 1 và mọi p ≥ 1. Thứ tự tăng dần được đảm bảo theo mục 2.4.

Ví dụ: N = 20, M = 3, C = 5 cho 18 vị trí bắt đầu và K = 4 khối.

| Khối | Sở hữu [L, R) | Quét [L, E) | p = 2, schedule(static) |
|---|---|---|---|
| 0 | [0, 5) | [0, 7) | luồng 0 |
| 1 | [5, 10) | [5, 12) | luồng 0 |
| 2 | [10, 15) | [10, 17) | luồng 1 |
| 3 | [15, 18) | [15, 20) | luồng 1 |

---

## 4. Bản đọc theo khối (streaming)

Mục tiêu: tìm kiếm trên tệp lớn mà **không nạp cả tệp vào RAM**. Phân hoạch, overlap và
ánh xạ giữ nguyên như mục 2 và 3. Điểm khác là mỗi khối được đọc từ tệp ngay trước khi quét.

- **Phối hợp với module I/O (TV3):** mỗi luồng tạo một `FileRangeReader` riêng, tức là một
  handle tệp riêng. Nhờ vậy vị trí đọc (`fseek`) của luồng này không bị luồng khác thay đổi.
  `FileRangeReader` đọc ở chế độ binary, dùng offset 64 bit (tệp lớn hơn 2 GB) và mở được
  tên tệp có dấu tiếng Việt.
- Với mỗi khối, luồng gọi `readAt(L, E − L, buffer)` rồi chạy `kmpScan` trên bộ đệm với
  `base = L` để đổi vị trí trong bộ đệm thành vị trí trong tệp. Bộ đệm được dùng lại giữa
  các khối của cùng luồng.
- **Bộ nhớ:** mỗi luồng giữ tối đa C + M − 1 byte, tổng cộng O(p·(C + M)), **không phụ
  thuộc N**.
- **Đọc tệp song song:** các luồng đọc những vùng khác nhau của tệp cùng lúc. Khi tệp đã
  nằm trong page cache, việc đọc chủ yếu là sao chép bộ nhớ, nên tốc độ tăng theo số luồng.
  Khi đọc lạnh, tốc độ bị giới hạn bởi ổ đĩa.
- **Xử lý lỗi:** exception không được thoát khỏi vùng song song OpenMP (sẽ gọi
  `std::terminate`). Vì vậy mỗi luồng tự bắt lỗi, ghi lỗi đầu tiên trong
  `#pragma omp critical`, bỏ qua các khối còn lại, và luồng chính ném lại lỗi sau vùng song song.

So sánh với bản trên RAM:

| | Bản RAM (`par`) | Bản đọc theo khối (`stream`) |
|---|---|---|
| Bộ nhớ | N byte (cả tệp) | p·(C + M − 1) byte |
| Đọc tệp | `readAllFile` **tuần tự**, trước khi tìm | Song song, xen kẽ với tìm kiếm trong từng luồng |
| Việc thừa | Quét thêm overlap | Quét **và đọc lại** overlap; thêm một lần `fseek` + `fread` mỗi khối |
| C quá nhỏ | Chỉ tốn chi phí chia việc | Rất nhiều lời gọi đọc tệp nhỏ, chậm rõ rệt |

---

## 5. PCAM cho tích vô hướng

S = Σ A[i]·B[i], i = 0 .. n − 1.

- **Partitioning:** n tác vụ, tác vụ i tính A[i]·B[i]. Các tác vụ hoàn toàn độc lập.
- **Communication:** chỉ có phép **rút gọn (reduction)** toàn cục: cộng n tích thành một tổng.
  Nếu làm theo dạng cây thì cần log₂ p bước sau khi mỗi luồng có tổng riêng.
- **Agglomeration:** gộp n/p phần tử liên tiếp cho mỗi luồng. Mỗi luồng tính tổng riêng
  trên khối của mình, nên số lần giao tiếp giảm từ n xuống p.
- **Mapping:** `#pragma omp parallel for schedule(static) reduction(+ : sum)`. Mỗi luồng
  nhận một khối liên tiếp. Mệnh đề `reduction` cho mỗi luồng một bản sao `sum` khởi tạo
  bằng 0, rồi OpenMP cộng các bản sao vào `sum` gốc một lần, có đồng bộ, ở cuối vòng lặp.
  Số luồng lấy từ `omp_set_num_threads()` của phía gọi, theo quy ước trong `DotProduct.h`.

**Giới hạn do băng thông bộ nhớ.** Mỗi phần tử cần đọc 16 byte (hai số `double`) nhưng chỉ
có 2 phép tính (một nhân, một cộng). Cường độ tính toán là 2/16 = 0,125 phép tính/byte,
rất thấp. Thời gian vì vậy bị chặn dưới bởi 16n / (băng thông bộ nhớ), không phụ thuộc số
lõi. Khi vài luồng đã dùng hết băng thông thì thêm luồng gần như không nhanh hơn. Vì vậy
speedup của tích vô hướng được dự đoán sẽ **bão hòa sớm**, thấp hơn hẳn số luồng. Khi
vector nằm vừa trong cache L2/L3 (n nhỏ), giới hạn này lỏng hơn.

**Sai số dấu phẩy động.** Phép cộng số thực không có tính kết hợp, nên đổi thứ tự cộng làm
kết quả lệch ở vài bit cuối. Bản song song cộng p tổng con, mỗi tổng n/p số hạng, nên chặn
sai số làm tròn tỉ lệ với khoảng n/p + p thay vì n như bản tuần tự. Vì vậy kết quả song song
thường **không kém chính xác hơn** bản tuần tự. Benchmark (`pts_bench_dot`) so cả hai với
tổng tham chiếu tính bằng `long double` có bù Kahan. Với dữ liệu số nguyên nhỏ, mọi thứ tự
cộng đều cho kết quả chính xác tuyệt đối, và test kiểm tra bằng phép so sánh `==`.

---

## 6. Kỹ thuật OpenMP và an toàn luồng

| Kỹ thuật | Dùng ở đâu | Tác dụng |
|---|---|---|
| `#pragma omp parallel num_threads(t)` | KMP (RAM, streaming) | Tạo nhóm t = min(p, K) luồng |
| `#pragma omp for schedule(static)` | KMP, tích vô hướng | Chia khối liên tiếp theo thứ tự luồng (mục 2.4) |
| `reduction(+ : sum)` | Tích vô hướng | Tổng riêng mỗi luồng, gộp có đồng bộ một lần |
| `omp_get_thread_num()` | KMP | Chọn vector kết quả riêng `parts[tid]` |
| `#pragma omp critical(kmp_streaming_error)` | Streaming | Ghi lỗi đầu tiên, ít khi xảy ra nên không ảnh hưởng tốc độ |
| Barrier ngầm cuối `omp for` / `omp parallel` | Tất cả | Đảm bảo mọi luồng ghi xong trước khi luồng chính nối kết quả |
| Biến khai báo trong vùng song song | Streaming (`reader`, `buffer`, `ok`) | Riêng từng luồng, không cần mệnh đề `private` |

Không có biến nào bị nhiều luồng ghi mà không có đồng bộ:
- `text`, `pattern`, `lps`, `A`, `B` chỉ được đọc.
- Kết quả mỗi luồng nằm trong vùng nhớ riêng.
- Biến báo lỗi chỉ được ghi trong `critical`.
- `sum` dùng `reduction`.

Phân tích chi tiết từng biến, test stress và phần cố tình cài lỗi để kiểm chứng nằm trong
[race_condition.md](race_condition.md).

Một điểm hiệu năng còn có thể cải thiện: các đối tượng vector trong `parts` nằm sát nhau
trong bộ nhớ, nên `push_back` của các luồng có thể gây **false sharing** khi có rất nhiều
lần khớp. Kết quả vẫn đúng, chỉ chậm hơn.

**Kiểm thử song song:**

| Test | Người viết | Nội dung |
|---|---|---|
| `test_search_correctness` | TV3 | 3 bản KMP so với ca viết tay, `cases.json` và tìm vét cạn; C = 1 .. M + 3, 1–8 luồng |
| `test_dot_product` | TV3 | Kết quả chính xác với số nguyên, sai số ≤ 1e-9 với số thực, 1–12 luồng |
| `test_race_condition` | TV2 | Chạy lặp tới 64 luồng, dữ liệu khớp dày đặc, so sánh chính xác với bản tuần tự |
| `scripts/run_race_mutants.ps1` | TV2 | Cố ý cài 4 lỗi race / sai thứ tự để chứng minh test phát hiện được |

---

## 7. Mô hình thời gian và các điểm cần phân tích trong thực nghiệm

**KMP trên RAM.**
T_par ≈ T_LPS + c·(N + K·(M − 1)) / p + T_gộp, với T_gộp = O(R) (nối kết quả, tuần tự).
- Thời gian tổng (`total_s`) còn gồm `readAllFile`, phần này **tuần tự**. Theo định luật
  Amdahl, nếu phần đọc tệp chiếm tỉ lệ f của thời gian tuần tự thì speedup tổng ≤ 1/f.
  Vì vậy cần so cả `speedup_search` (chỉ phần tìm) và `speedup_total`.
- Với mẫu khớp rất nhiều lần (R lớn), T_gộp và việc ghi kết quả trở nên đáng kể.

**Streaming.** Phần đọc tệp được song song hóa, nên `speedup_total` có thể cao hơn bản RAM
khi tệp đã nằm trong page cache.

**Tích vô hướng.** Speedup bị chặn bởi băng thông bộ nhớ (mục 5).

Số liệu dưới đây đo trên máy Core Ultra 7 155H, là trung vị của 5 lượt đo, lấy từ
`results/ultra7-155h/summary_search.csv` và `summary_dot.csv` (do `scripts/plot_results.py` tạo từ số liệu thô).
Biểu đồ nằm trong `results/ultra7-155h/charts/`. Phân tích đầy đủ ở chương 6 của báo cáo (`docs/bao-cao/main.pdf`).

### 7.1 KMP: speedup theo số luồng

Corpus english, tệp 200 MiB, C = 1 MiB, 1 mẫu. Biểu đồ: `speedup_vs_threads_english200_p1.png`,
`efficiency_vs_threads_english200_p1.png`.

| Luồng | `par` search_s | speedup_search | efficiency | `par` total_s | speedup_total | `stream` total_s | speedup_total |
|---|---|---|---|---|---|---|---|
| seq | 0,577 | 1 | 1 | 0,663 | 1 | – | – |
| 1 | 0,590 | 0,98 | 0,98 | 0,677 | 0,98 | 0,610 | 1,09 |
| 2 | 0,294 | 1,96 | 0,98 | 0,379 | 1,75 | 0,304 | 2,18 |
| 4 | 0,156 | 3,70 | 0,93 | 0,239 | 2,77 | 0,161 | 4,13 |
| 8 | 0,092 | 6,31 | 0,79 | 0,178 | 3,72 | 0,093 | 7,09 |
| 12 | 0,080 | 7,22 | 0,60 | 0,169 | 3,93 | 0,078 | 8,50 |

### 7.2 KMP: ảnh hưởng của chunkSize

p = 12. Biểu đồ: `time_vs_chunk_english200_p1.png`.

| C | `par` search_s | `stream` total_s |
|---|---|---|
| 64 KiB | 0,075 | 0,081 |
| 256 KiB | 0,072 | 0,076 |
| 1 MiB | 0,080 | 0,078 |
| 4 MiB | 0,089 | 0,089 |

### 7.3 RAM so với đọc theo khối

Ở 12 luồng, C = 1 MiB, `stream` mất 0,078 s so với 0,169 s của `par`. Biểu đồ:
`read_all_vs_stream_english200_p1.png`. Đây là cache nóng (tệp đã nằm trong page cache của Windows),
không phải đọc đĩa lạnh.

### 7.4 Tích vô hướng

Biểu đồ: `dot_speedup_vs_threads.png`, `dot_time_vs_n.png`.

| n | Luồng | compute_s (median) | speedup | efficiency | rel_err lớn nhất |
|---|---|---|---|---|---|
| 5·10⁷ | seq | 0,0344 | 1,00 | 1,00 | 3.6e−13 |
| 5·10⁷ | 1 | 0,0363 | 0,95 | 0,95 | 3.6e−13 |
| 5·10⁷ | 2 | 0,0226 | 1,52 | 0,76 | 1.0e−13 |
| 5·10⁷ | 4 | 0,0158 | 2,18 | 0,55 | 6.4e−14 |
| 5·10⁷ | 8 | 0,0123 | 2,79 | 0,35 | 6.0e−14 |
| 5·10⁷ | 12 | 0,0108 | 3,18 | 0,26 | 6.0e−14 |

### 7.5 Nhận xét

1. Speedup phần tìm gần tuyến tính tới 4 luồng (efficiency 0,93), rồi giảm còn 0,79 ở 8 luồng và
   0,60 ở 12 luồng. Máy có 6 P-core, nên phần tăng thêm phải đến từ E-core hoặc Hyper-Threading.
   Ánh xạ tĩnh trên CPU lai (mục 2.4) là lời giải thích hợp lý, nhưng nhóm chưa ghim luồng để kiểm chứng.
2. Ở 12 luồng, `speedup_total` của `par` là 3,93, còn `speedup_search` là 7,22. Đọc tệp chiếm
   f ≈ 12,3% thời gian tuần tự, nên theo Amdahl speedup tổng ở 12 luồng không quá 5,1.
3. Ở 12 luồng, C = 256 KiB nhanh nhất cho cả hai bản. Với `stream`, C = 64 KiB chỉ chậm hơn
   khoảng 6%, còn C = 4 MiB chậm hơn khoảng 16%.
4. Tích vô hướng với n = 5·10⁷ vẫn tăng tới 12 luồng nhưng efficiency chỉ còn 0,26. Băng thông đạt được
   16n / compute_s ≈ 74 GB/s. Kết quả phù hợp với dự đoán bị giới hạn bởi băng thông bộ nhớ (mục 5).
5. Sai số tương đối lớn nhất so với tổng tham chiếu ở n = 5·10⁷ là 3.6e-13 với bản tuần tự và 6.0e-14 với 12 luồng,
   thấp hơn nhiều so với ngưỡng 1e-9 của bộ kiểm thử.
