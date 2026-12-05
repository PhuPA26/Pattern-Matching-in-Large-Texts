# Tìm kiếm mẫu trong văn bản lớn — dữ liệu cho Chủ đề 7

Bộ dữ liệu phục vụ đồ án **Tính toán song song**: tìm tất cả vị trí của một hoặc
nhiều mẫu bằng KMP, Rabin–Karp hoặc Aho–Corasick; kiểm tra ranh giới khối và so
sánh đọc toàn bộ với đọc theo khối.

Các tệp dữ liệu thật đã được tải vào `data/corpora/`. Dùng
`data/benchmark_manifest.json` để xem **kích thước và SHA-256 thực tế**, và
`data/verification_report.json` để xem kết quả kiểm chứng.

## Dữ liệu được chọn

| ID | Tệp trong `data/corpora/` | Kích thước | Mục đích |
|---|---|---:|---|
| `enwik9` | `enwik9.txt` | 1.000.000.000 byte | Tệp đơn 1 GB, văn bản bách khoa và markup |
| `english200` | `english.200MB.txt` | 200 MiB | Văn xuôi tiếng Anh, từ/cụm từ tự nhiên |
| `sources200` | `sources.200MB.txt` | 200 MiB | Mã nguồn, dấu câu, định danh, tiền tố lặp |
| `dblp200` | `dblp.xml.200MB.txt` | 200 MiB | Thẻ XML, tên tác giả, tiêu đề tài liệu |
| `dna200` | `dna.200MB.txt` | 200 MiB | Bảng chữ cái nhỏ, nhiều cấu trúc lặp |
| `proteins200` | `proteins.200MB.txt` | 200 MiB | Chuỗi protein, phân bố ký hiệu khác DNA |
| `vietnamese1m` | `vie_wikipedia_2021_1M.txt` | 134.697.442 byte; 1.000.000 câu | Tiếng Việt có dấu, UTF-8 nhiều byte |
| `boundary_stress` | `boundary_stress.txt` | 64 MiB + 64 KiB | Dữ liệu sinh để bắt lỗi, có mốc vị trí biết trước |

**1 MiB = 1.048.576 byte; 1 GB = 1.000.000.000 byte.** Tên `200MB` từ
Pizza&Chili thực tế tương ứng 200 MiB. Tổng dữ liệu thật là **2.183.273.442
byte (2,18 GB)**; cộng corpus sinh là **2.250.447.842 byte (2,25 GB)**.
Archive và các tệp phụ trợ chiếm thêm dung lượng. Bản cắt 200 MiB và `enwik9` không nhất thiết kết thúc ở
ranh giới tài liệu hoặc tạo thành một tài liệu XML hoàn chỉnh.

Nguồn chính thức:

- [Pizza&Chili Text Collection](https://pizzachili.dcc.uchile.cl/texts.html): năm miền dữ liệu được dùng rộng rãi trong thực nghiệm tìm kiếm/chỉ mục văn bản.
- [Matt Mahoney — About the Test Data](https://mattmahoney.net/dc/textdata.html): mô tả `enwik9`, kích thước và MD5 công bố. Tệp giữ nguyên byte, đối chiếu MD5 `e206c3450ac99950df65bf70ef61a12d`.
- [Leipzig Corpora Collection — Vietnamese](https://wortschatz.uni-leipzig.de/en/download/Vietnamese) và [archive Wikipedia tiếng Việt 2021, 1M câu](https://downloads.wortschatz-leipzig.de/corpora/vie_wikipedia_2021_1M.tar.gz).

Đây là các snapshot cố định để tái lập thực nghiệm, không phải dữ liệu tin tức
mới nhất. Với Leipzig, chỉ bỏ `ID<TAB>` đầu mỗi dòng; không bỏ dấu, đổi chữ
hoa/thường hay chuẩn hóa Unicode. Thứ tự câu là thứ tự do corpus công bố, không
phải văn bản Wikipedia liên tục nguyên bản. Dữ liệu tiếng Việt kiểm tra thêm
vấn đề mã hóa mà các bộ DNA/XML ASCII không thể hiện rõ.

## Cấu trúc

```text
data/
  catalog.json                # URL, nguồn, mô tả, kích thước kỳ vọng
  manifest.json               # Biên nhận tải 7 corpus thật + checksum
  benchmark_manifest.json     # Danh sách corpus dùng được + cấu hình gợi ý
  verification_report.json    # Kết quả kiểm tra trên các tệp thực tế
  corpora/                    # Tệp đã giải nén, đầu vào benchmark
  cache/                      # Archive gốc để tái lập và kiểm CRC
  samples/                    # Bản đầu 1 MiB mỗi corpus để chạy thử
  patterns/<id>.json          # 1.000 mẫu riêng biệt/corpus; nhóm 1/10/100/1000
  patterns/<id>.hex.txt       # Mỗi dòng một mẫu hex, thuận tiện đọc từ C/C++
  ground_truth/<id>.json      # Số khớp và tham chiếu danh sách vị trí đầy đủ
  ground_truth/positions/     # Vị trí dạng uint64 little-endian
  fixtures/                   # Ca nhỏ, tệp rỗng và đáp án kiểm thủ công
  metadata/                   # Biên nhận tải, README nguồn và vị trí cấy mẫu
scripts/
  download_datasets.py
  prepare_benchmarks.py
  verify_datasets.py
```

## Tải lại và kiểm chứng

Chỉ cần **Python 3.10+**, không cần cài thư viện. Từ thư mục gốc của repo:

```powershell
python scripts/download_datasets.py --workers 3
python scripts/prepare_benchmarks.py
python scripts/verify_datasets.py
```

Lệnh tải kiểm tra archive, kích thước đầu ra và SHA-256; riêng `enwik9` kiểm
thêm MD5 từ nguồn. Các SHA-256 còn lại là dấu vân tay tính tại máy, **không phải
checksum do nhà cung cấp công bố**. Biên nhận ghi cả checksum archive gốc.
Chạy lại lệnh tải sẽ kiểm lại và dùng tệp đã có. Tải dở có thể tiếp tục bằng
HTTP Range nếu máy chủ hỗ trợ. Cần khoảng 4 GB trống cho corpus, archive và
kết quả phụ trợ.

Tải riêng một số bộ:

```powershell
python scripts/download_datasets.py --ids enwik9 dna200 vietnamese1m
```

Kiểm tra lại với kích thước khối khác:

```powershell
python scripts/verify_datasets.py --block-bytes 4194304
python scripts/verify_datasets.py --ids boundary_stress --block-bytes 4096
```

## Mẫu tìm kiếm và đáp án

Mỗi corpus có **1.000 mẫu khác nhau**, chọn có seed `20261029`; các workload
1, 10, 100, 1.000 mẫu lồng nhau và dùng chung cho mọi thuật toán. Mẫu bao gồm
cụm có thật, tiền tố chung, chuỗi quanh ranh giới khối và mẫu vắng mặt.
`boundary_stress` thêm mẫu chồng lấp, CRLF, hai dạng Unicode NFC/NFD, mẫu dài
65.537 byte và trường hợp gần khớp với tiền tố dài.

Quy ước bắt buộc để đối chiếu:

- Tìm chính xác **theo byte**, phân biệt hoa/thường; vị trí bắt đầu từ **0**.
- Tính cả các khớp chồng lấp: `ABA` trong `ABABABA` ở `0, 2, 4`.
- `hex` là nội dung mẫu có tính quyết định. `text_utf8` chỉ là cách hiển thị;
  một mẫu byte cắt giữa ký tự UTF-8 có thể có trường này bằng `null`.
- Không tự ý chuẩn hóa Unicode. NFC và NFD có thể nhìn giống nhau nhưng byte khác nhau.
- Mẫu rỗng không được đưa vào workload. Có ca mẫu dài hơn tệp và tệp rỗng.

Để nạp mẫu từ C/C++ mà không cần thư viện JSON, đọc `patterns/<id>.hex.txt`,
giải mã mỗi cặp ký tự hex thành một byte. Dòng thứ `i + 1` tương ứng ID
`pXXXX` với số `i` bắt đầu từ 0; lấy 1/10/100/1.000 dòng đầu để tạo workload.
Định dạng này giữ được cả mẫu chứa xuống dòng và byte UTF-8 chưa hoàn chỉnh.

**Đáp án đầy đủ đã tính cho các mẫu có `oracle: true`**, gồm các ca quan trọng;
không khẳng định đã có đáp án toàn bộ cho cả 1.000 mẫu. Các mẫu lấy ngẫu nhiên
còn lại có `sampled_offset`, đã kiểm tra rằng mẫu thật sự ở đúng vị trí đó.
Đáp án của corpus đầy đủ không áp dụng cho tệp mẫu 1 MiB.

Mỗi tệp `.u64` chứa liên tiếp các vị trí tăng dần, mỗi số 8 byte, little-endian.
Các JSON ghi số khớp, 10 vị trí đầu/cuối và SHA-256 của **toàn bộ** danh sách.
`verify_datasets.py` so từng vị trí từ bộ đọc khối với danh sách tham chiếu;
đồng thời kiểm tra các ca nhỏ với cách đọc toàn bộ. Đây là kiểm chứng tính
đúng, chưa phải kết quả tốc độ của ba thuật toán cần triển khai.

Ví dụ đọc mẫu và đáp án:

```python
import json, struct
from pathlib import Path

pool = json.loads(Path('data/patterns/english200.json').read_text(encoding='utf-8'))
ids = pool['workloads']['10']
patterns = {p['id']: bytes.fromhex(p['hex']) for p in pool['patterns'] if p['id'] in ids}
truth = json.loads(Path('data/ground_truth/english200.json').read_text(encoding='utf-8'))
item = truth['patterns'][0]
with open(item['positions_path'], 'rb') as f:
    for _ in range(min(item['count'], 10)):
        print(struct.unpack('<Q', f.read(8))[0])
```

## Gợi ý ma trận thí nghiệm

| Trục | Giá trị |
|---|---|
| Corpus | Chạy riêng cả 7 corpus thật; báo cáo stress test riêng |
| Số mẫu | 1, 10, 100, 1.000 |
| Đọc dữ liệu | Đọc toàn bộ vào RAM; đọc theo khối |
| Kích thước khối | 4 KiB, 64 KiB, 1 MiB, 4 MiB, 16 MiB, 64 MiB |
| Số worker | 1, 2, 4, 8; giới hạn theo số lõi máy |
| Kích thước đầu vào | Prefix 1/10/50/100/200 MiB; thêm toàn bộ `enwik9` |
| Chỉ số | Wall time, MiB/s, peak RAM, số khớp, tính đúng của vị trí |

Với nhiều worker xử lý các vùng độc lập `[start, end)`, đọc thêm tối đa
`max_pattern_length - 1` byte ở cuối vùng và **chỉ xuất khớp có vị trí bắt đầu
trong vùng được giao**. Nhờ vậy giữ được mẫu cắt qua ranh giới và tránh đếm
trùng. Với KMP/Aho–Corasick tuần tự theo khối, có thể giữ trạng thái giữa các
lần đọc; không reset trạng thái ở mỗi khối. Rabin–Karp cần so sánh byte thật
khi hash trùng.

Khi đo, ghi riêng thời gian đọc, xây cấu trúc mẫu, tìm kiếm và ghi kết quả;
báo cả tổng end-to-end. So cùng dữ liệu/mẫu, chạy lặp và báo median. Ghi rõ
CPU, RAM, ổ đĩa, ngôn ngữ và số worker. Phân biệt lượt chạy có cache hệ điều
hành với lượt đọc lạnh; đổi kích thước khối không tự tạo ra lượt đọc lạnh.
`mmap.find` trong công cụ oracle là bộ tham chiếu tính đúng, không đại diện cho
đọc toàn bộ vào RAM hay cho tốc độ KMP/Aho–Corasick tự cài đặt.

## Lưu trong repo và quyền sử dụng

Dữ liệu lớn **đang nằm trong thư mục repo trên ổ đĩa**. `.gitignore` bỏ qua
corpus, archive, sample và các danh sách vị trí lớn để tránh làm nặng lịch sử
Git; catalog, script, thông tin nguồn và các JSON mô tả vẫn có thể commit.
`.gitattributes` ngăn Git tự chuyển LF/CRLF trong dữ liệu, vì việc đó làm sai
offset. Không có thao tác push dữ liệu lên dịch vụ bên ngoài.

Xem `data/SOURCES.md` và `data/catalog.json` về nguồn và điều khoản. Mã tải
không thay đổi quyền của các bộ dữ liệu gốc.
