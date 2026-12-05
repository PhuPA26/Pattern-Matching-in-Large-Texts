# Nguồn dữ liệu và ghi công

Ngày chọn nguồn: **29/10/2026**. Thời điểm tải thực tế, URL và dấu vân tay
được lưu tại `metadata/downloads/*.json` và `manifest.json`.

## Pizza&Chili

- Trang chính: https://pizzachili.dcc.uchile.cl/texts.html
- Tệp: `english.200MB.gz`, `sources.200MB.gz`, `dblp.xml.200MB.gz`,
  `dna.200MB.gz`, `proteins.200MB.gz`.
- Công trình liên quan: Paolo Ferragina, Rodrigo González, Gonzalo Navarro,
  Rossano Venturini, *Compressed Text Indexes: From Theory to Practice!*,
  https://arxiv.org/abs/0712.3360.
- Corpus tổng hợp từ các nguồn có điều khoản riêng: Project Gutenberg,
  Linux/GCC, DBLP và Swiss-Prot. Trang tập hợp không cung cấp một giấy phép
  thống nhất rõ ràng cho tất cả các tệp. Giữ ghi công và tra điều khoản nguồn
  trước khi phân phối lại. Repo này không gán MIT/CC0 cho dữ liệu gốc.

## enwik9

- Tác giả trang benchmark: Matt Mahoney.
- Mô tả và checksum: https://mattmahoney.net/dc/textdata.html
- Archive: https://mattmahoney.net/dc/enwik9.zip
- Nguồn văn bản: snapshot Wikipedia tiếng Anh tháng 3/2006, lấy đúng
  1.000.000.000 byte đầu. MD5 công bố:
  `e206c3450ac99950df65bf70ef61a12d`.
- Giữ thông tin Wikipedia và đối chiếu điều khoản snapshot lịch sử, thuộc
  thời kỳ GFDL; không tự áp dụng một giấy phép hiện đại cho bản lịch sử.

## Tiếng Việt — Leipzig Corpora Collection

- Đơn vị: Leipzig University, Leipzig Corpora Collection.
- Trang tải: https://wortschatz.uni-leipzig.de/en/download/Vietnamese
- Archive: https://downloads.wortschatz-leipzig.de/corpora/vie_wikipedia_2021_1M.tar.gz
- Điều khoản: https://wortschatz.uni-leipzig.de/en/usage
- Trích dẫn: Dirk Goldhahn, Thomas Eckart, Uwe Quasthoff (2012),
  *Building Large Monolingual Dictionaries at the Leipzig Corpora Collection:
  From 100 to 200 Languages*, LREC 2012.
- Chỉ giữ nội dung 1.000.000 câu; bỏ ID số và TAB đầu dòng. Không sắp xếp lại,
  không chuyển mã, không chuẩn hóa Unicode. README có trong archive được lưu
  riêng dưới `metadata/leipzig/` nếu tìm thấy.
- Archive đã tải không chứa README hay tệp giấy phép riêng; các bảng từ,
  đồng xuất hiện và nguồn vẫn còn trong archive gốc ở `cache/`.
- Trang điều khoản trực tiếp có lớp bảo vệ bot vào thời điểm tìm nguồn;
  không suy diễn phiên bản giấy phép từ các trang mirror. Tham khảo README
  đính kèm và điều khoản chính thức khi trích dẫn hoặc chia sẻ lại.

## Dữ liệu sinh tại repo

`boundary_stress.txt`, `fixtures/` được sinh bằng script với seed cố định,
phục vụ kiểm chứng. Các vị trí cấy mẫu nằm trong
`metadata/synthetic_plantings.json`. Không dùng chúng để đại diện cho sự đa
dạng của corpus thu thập thật.
