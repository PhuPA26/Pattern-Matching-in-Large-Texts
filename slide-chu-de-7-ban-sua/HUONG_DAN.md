# Biên dịch slide Chủ đề 7 (bản đã sửa, 16/12/2026)

Bản này KHÔNG cần Python, KHÔNG cần minted, KHÔNG cần `-shell-escape`.
Font Lato được kèm sẵn trong `fonts/`. Mọi ảnh của theme nằm trong `assets/`.

## Cách 1: Terminal (MiKTeX hoặc TeX Live)
Mở terminal ngay trong thư mục chứa `slide_chu_de_7.tex`, chạy lần lượt:

    lualatex slide_chu_de_7.tex
    biber slide_chu_de_7
    lualatex slide_chu_de_7.tex
    lualatex slide_chu_de_7.tex

Hoặc gọn một lệnh (MiKTeX cần cài Perl, ví dụ Strawberry Perl):

    latexmk slide_chu_de_7.tex

`latexmkrc` đi kèm đã ép dùng LuaLaTeX + biber.

## Cách 2: VS Code + LaTeX Workshop
Mở đúng thư mục này (File > Open Folder), mở `slide_chu_de_7.tex`, bấm Build.
Nếu Build báo lỗi recipe, chọn recipe "latexmk (latexmkrc)" hoặc chạy Cách 1.
Lần đầu MiKTeX có thể hỏi cài thêm gói: chọn Install.

## Cách 3: Overleaf
New Project > Upload Project > chọn file zip. Menu > Compiler: LuaLaTeX. Recompile.

## Lưu ý
- Số liệu đo (ô đỏ "điền") nằm trong `so_lieu.tex`: nhóm tự điền từ kết quả chạy thật.
- Biểu đồ: chép PNG do `plot_results.py` sinh ra vào `charts/` (cùng tên file), slide tự nhận.
- Nếu vẫn lỗi: gửi 20 dòng cuối của `slide_chu_de_7.log` (phần có dấu `!`).
