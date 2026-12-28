"""Sinh bảng LaTeX và biểu đồ của báo cáo từ các tệp summary_*.csv trong results/.

    python docs/bao-cao/sinh_so_lieu.py

Máy A = Intel Core Ultra 7 155H (results/ultra7-155h), máy B = Intel Core i5-12450HX (results).
Đầu ra: chuong/bang-*.tex, phuluc/phuluc-c.tex, hinh/*.pdf. Không sửa tay các tệp này.
Script chỉ định dạng lại số liệu đã đo, không tạo thêm số nào.
"""
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, NullLocator

HERE = Path(__file__).resolve().parent
RES = HERE.parent.parent / "results"
MIB = 1 << 20
TH = [1, 2, 4, 8, 12]


def load(path):
    out = []
    for r in csv.DictReader(open(path, newline="", encoding="utf-8")):
        for k, v in r.items():
            try:
                r[k] = float(v) if v != "" else None
            except ValueError:
                pass
        out.append(r)
    return out


A, B = load(RES / "ultra7-155h/summary_search.csv"), load(RES / "summary_search.csv")
DA, DB = load(RES / "ultra7-155h/summary_dot.csv"), load(RES / "summary_dot.csv")


def get(rows, mode, p=1, c=MIB, ds="english200", mib=None, np=1):
    f = [r for r in rows if r["dataset"] == ds and r["num_patterns"] == np and r["mode"] == mode]
    mib = mib or max(r["file_mib"] for r in f)
    f = [r for r in f if abs(r["file_mib"] - mib) < 0.5 and r["threads"] == p
         and (mode == "seq" or r["chunk_bytes"] == c)]
    assert len(f) == 1, (mode, p, c, ds, mib, np, len(f))
    return f[0]


def dot(rows, n, mode, p=1):
    return next(r for r in rows if r["n"] == n and r["mode"] == mode and r["threads"] == p)


def vn(x, d):
    if x is None:
        return "--"
    return f"{x:.{d}f}".replace(".", ",")


def write(name, text):
    (HERE / name).write_text("% Tệp sinh tự động bởi sinh_so_lieu.py, không sửa tay\n" + text, encoding="utf-8", newline="\n")


def table(name, label, caption, cols, head, rows, note, size=r"\small"):
    body = "\n".join(r if r.startswith(r"\addlinespace") else r + r" \\" for r in rows)
    write(f"chuong/bang-{name}.tex", f"""\\begin{{table}}[!htbp]
\\caption{{{caption}}}\\label{{tab:{label}}}
{size}\\begin{{tabular*}}{{\\linewidth}}{{@{{\\extracolsep{{\\fill}}}}{cols}@{{}}}}
\\toprule
{head} \\\\
\\midrule
{body}
\\bottomrule
\\end{{tabular*}}
\\ghichu{{{note}}}
\\end{{table}}
""")


M = {m: r"\ma{%s}" % m for m in ("seq", "par", "stream")}

# ---------------------------------------------------------------- Máy A
rows = []
for m, p in [("seq", 1), ("par", 1), ("par", 12), ("stream", 1), ("stream", 12)]:
    r = get(A, m, p)
    rows.append(" & ".join([M[m], str(p), vn(r["io_median_s"], 3) if m != "stream" else "trong tìm",
                            vn(r["impl_preprocess_median_s"] * 1000, 4), vn(r["search_median_s"], 3),
                            vn(r["impl_merge_median_s"] * 1000, 2) if r["impl_merge_median_s"] is not None else "--",
                            vn(r["total_median_s"], 3)]))
table("phamvi", "phamvi", r"Thời gian theo phạm vi trên máy A (english 200 MiB, một mẫu)", "lrrrrrr",
      r"Chế độ & $p$ & Đọc tệp (s) & Dựng LPS (ms) & Tìm (s) & Gộp (ms) & Tổng (s)", rows,
      r"$C = 1$~MiB. Cột \emph{Tìm} đã gồm dựng LPS và gộp. Mỗi ô là trung vị riêng của 5 lượt đo nên tổng các cột "
      r"có thể lệch nhẹ so với cột \emph{Tổng}.")

rows = []
s = get(A, "seq")
rows.append(" & ".join(["seq", vn(s["search_median_s"], 3), "1,00", "1,00", vn(s["total_median_s"], 3), "1,00", "1,00", "--", "--", "--"]))
for p in TH:
    a, t = get(A, "par", p), get(A, "stream", p)
    rows.append(" & ".join([str(p)] + [vn(a["search_median_s"], 3), vn(a["speedup_search"], 2), vn(a["efficiency_search"], 2),
                            vn(a["total_median_s"], 3), vn(a["speedup_total"], 2), vn(a["efficiency_total"], 2),
                            vn(t["total_median_s"], 3), vn(t["speedup_total"], 2), vn(t["efficiency_total"], 2)]))
HEAD3 = (r"& \multicolumn{3}{c}{\ma{par}, phần tìm} & \multicolumn{3}{c}{\ma{par}, tổng} & \multicolumn{3}{c}{\ma{stream}, tổng} \\"
         "\n" r"\cmidrule(lr){2-4}\cmidrule(lr){5-7}\cmidrule(l){8-10}" "\n"
         r"$p$ & $T$ (s) & $S_p$ & $E_p$ & $T$ (s) & $S_p$ & $E_p$ & $T$ (s) & $S_p$ & $E_p$")
table("luong", "luong", "Speedup và efficiency theo số luồng trên máy A (english 200 MiB)", "lrrrrrrrrr", HEAD3, rows,
      r"Một mẫu, $C = 1$~MiB. $T$ là trung vị của 5 lượt đo; $S_p$ và $E_p$ so với bản \ma{seq} cùng phạm vi thời gian.")

rows = []
for c in (64, 256, 1024, 4096):
    rows.append(" & ".join([f"{c} KiB" if c < 1024 else f"{c//1024} MiB", str(-(-(200 * 1024) // c)).replace("3200", r"3\,200")]
                           + [vn(get(A, m, p, c * 1024)[k], d) for m in ("par", "stream") for p in (8, 12)
                              for k, d in (("total_median_s", 3), ("speedup_total", 2))]))
table("khoi", "khoi", "Thời gian tổng và speedup theo kích thước khối trên máy A", "lrrrrrrrrr",
      r"& & \multicolumn{2}{c}{\ma{par}, 8 luồng} & \multicolumn{2}{c}{\ma{par}, 12 luồng} & \multicolumn{2}{c}{\ma{stream}, 8 luồng} & \multicolumn{2}{c}{\ma{stream}, 12 luồng} \\"
      "\n" r"\cmidrule(lr){3-4}\cmidrule(lr){5-6}\cmidrule(lr){7-8}\cmidrule(l){9-10}" "\n"
      r"$C$ & $K$ & $T$ (s) & $S_8$ & $T$ (s) & $S_{12}$ & $T$ (s) & $S_8$ & $T$ (s) & $S_{12}$", rows,
      r"english 200~MiB, một mẫu. $K$ là số khối.")

rows = []
for c in (64, 256, 1024, 4096):
    k = lambda mib: str(-(-(mib * 1024) // c))
    rows.append(" & ".join([f"{c} KiB" if c < 1024 else f"{c//1024} MiB", k(1)]
                           + [vn(get(A, m, 12, c * 1024, mib=1)["speedup_total"], 2) for m in ("par", "stream")] + [k(10)]
                           + [vn(get(A, m, 12, c * 1024, mib=10)["speedup_total"], 2) for m in ("par", "stream")]))
table("tepnho", "tepnho", "Speedup tổng với 12 luồng trên tệp nhỏ (máy A)", "lrrrrrr",
      r"& \multicolumn{3}{c}{Tệp 1 MiB} & \multicolumn{3}{c}{Tệp 10 MiB} \\" "\n" r"\cmidrule(lr){2-4}\cmidrule(l){5-7}" "\n"
      r"$C$ & $K$ & \ma{par} & \ma{stream} & $K$ & \ma{par} & \ma{stream}", rows,
      r"Chương trình dùng $\min(p, K)$ luồng, nên khi $K = 1$ chỉ có một luồng làm việc.")

rows = []
for mib in (1, 10, 50, 200):
    rows.append(" & ".join([f"{mib} MiB", vn(get(A, "seq", mib=mib)["total_median_s"], 4)]
                + [vn(get(A, m, p, mib=mib)[k], d) for m in ("par", "stream") for p, k, d in
                   ((8, "speedup_total", 2), (12, "speedup_total", 2), (12, "efficiency_total", 2))]))
table("kichthuoc", "kichthuoc", "Speedup tổng theo kích thước dữ liệu trên máy A", "lrrrrrrr",
      r"& & \multicolumn{3}{c}{\ma{par}} & \multicolumn{3}{c}{\ma{stream}} \\" "\n" r"\cmidrule(lr){3-5}\cmidrule(l){6-8}" "\n"
      r"Kích thước & \ma{seq} tổng (s) & $S_8$ & $S_{12}$ & $E_{12}$ & $S_8$ & $S_{12}$ & $E_{12}$", rows,
      r"Dữ liệu english cắt từ đầu tệp, một mẫu, $C = 1$~MiB.")

rows = []
for m, p in [("seq", 1)] + [(m, p) for m in ("par", "stream") for p in TH]:
    r = get(A, m, p)
    rows.append(" & ".join([M[m], str(p)] + [vn(r[k], 4) for k in ("total_median_s", "total_min_s", "total_max_s", "total_iqr_s", "total_std_s")]
                           + [vn(100 * r["total_iqr_s"] / r["total_median_s"], 1)]))
table("phantan", "phantan", "Độ phân tán của thời gian tổng trên máy A (english 200 MiB)", "lrrrrrrr",
      r"Chế độ & $p$ & Trung vị (s) & Nhỏ nhất & Lớn nhất & IQR & Độ lệch chuẩn & IQR/trung vị (\%)", rows,
      r"5 lượt đo mỗi cấu hình, một mẫu, $C = 1$~MiB.")

# ---------------------------------------------------------------- Máy B
SETS = [("english200", 1, "english, 1 mẫu"), ("english200", 10, "english, 10 mẫu"), ("dna200", 1, "dna"),
        ("sources200", 1, "sources"), ("enwik9", 1, "enwik9")]
rows = []
for ds, n, name in SETS:
    s, a, t = (get(B, m, p, ds=ds, np=n) for m, p in (("seq", 1), ("par", 12), ("stream", 12)))
    rows.append(" & ".join([name, vn(s["io_median_s"], 3), vn(s["search_median_s"], 3), vn(s["io_median_s"] / s["total_median_s"], 2),
                            vn(a["speedup_search"], 2), vn(a["speedup_total"], 2), vn(t["speedup_total"], 2),
                            vn(a["peak_mem_mib"], 0), vn(t["peak_mem_mib"], 0)]))
table("dulieu", "dulieu", "Ảnh hưởng của loại dữ liệu và số mẫu trên máy B", "lrrrrrrrr",
      r"& \multicolumn{3}{c}{\ma{seq}} & \multicolumn{3}{c}{Speedup, 12 luồng} & \multicolumn{2}{c}{RAM đỉnh (MiB)} \\" "\n"
      r"\cmidrule(lr){2-4}\cmidrule(lr){5-7}\cmidrule(l){8-9}" "\n"
      r"Dữ liệu & Đọc (s) & Tìm (s) & $f$ & \ma{par}, tìm & \ma{par}, tổng & \ma{stream} & \hspace*{1.6em}\ma{par} & \ma{stream}", rows,
      r"$C = 1$~MiB; $f$ là tỉ lệ thời gian đọc tệp trong tổng thời gian của bản \ma{seq}.")

for name, ds, n, cap in (("dna", "dna200", 1, "Kết quả trên dữ liệu dna 200 MiB (máy B)"),
                         ("sources", "sources200", 1, "Kết quả trên dữ liệu sources 200 MiB (máy B)"),
                         ("enwik", "enwik9", 1, "Kết quả trên dữ liệu enwik9 954 MiB (máy B)"),
                         ("multi", "english200", 10, "Kết quả khi tìm 10 mẫu trên english 200 MiB (máy B)")):
    s = get(B, "seq", ds=ds, np=n)
    rows = [" & ".join(["seq", vn(s["total_median_s"], 3), vn(s["total_iqr_s"], 3), "1,00", "1,00", vn(s["throughput_mib_s"], 0)] + ["--"] * 5)]
    for p in TH:
        rows.append(" & ".join([str(p)] + [vn(get(B, m, p, ds=ds, np=n)[k], d) for m in ("par", "stream") for k, d in
                    (("total_median_s", 3), ("total_iqr_s", 3), ("speedup_total", 2), ("efficiency_total", 2), ("throughput_mib_s", 0))]))
    table(name, name, cap, "lrrrrrrrrrr",
          r"& \multicolumn{5}{c}{\ma{par}} & \multicolumn{5}{c}{\ma{stream}} \\" "\n" r"\cmidrule(lr){2-6}\cmidrule(l){7-11}" "\n"
          r"$p$ & $T$ (s) & IQR & $S_p$ & $E_p$ & MiB/s & $T$ (s) & IQR & $S_p$ & $E_p$ & MiB/s", rows,
          r"Thời gian tổng, $C = 1$~MiB; MiB/s là lượng văn bản quét được mỗi giây" + (", nhân với số mẫu." if n > 1 else "."), r"\footnotesize")

rows = []
for lab, m, p in [("seq", "seq", 1)] + [(None, m, p) for m in ("par", "stream") for p in (2, 4, 8, 12)]:
    a, b = get(A, m, p), get(B, m, p)
    rows.append(" & ".join([M[m], str(p), vn(a["total_median_s"], 3), vn(a["speedup_total"], 2), vn(a["efficiency_total"], 2), vn(a["peak_mem_mib"], 0),
                            vn(b["total_median_s"], 3), vn(b["speedup_total"], 2), vn(b["efficiency_total"], 2), vn(b["peak_mem_mib"], 0)]))
table("haimay", "haimay", "Cùng một thực nghiệm trên hai máy (english 200 MiB, một mẫu)", "lrrrrrrrrr",
      r"& & \multicolumn{4}{c}{Máy A (Ultra 7 155H)} & \multicolumn{4}{c}{Máy B (i5-12450HX)} \\" "\n" r"\cmidrule(lr){3-6}\cmidrule(l){7-10}" "\n"
      r"Chế độ & $p$ & $T$ (s) & $S_p$ & $E_p$ & RAM & $T$ (s) & $S_p$ & $E_p$ & RAM", rows,
      r"Thời gian tổng, $C = 1$~MiB; RAM là bộ nhớ đỉnh của tiến trình (MiB). Speedup của mỗi máy so với bản \ma{seq} của chính máy đó.")

# ---------------------------------------------------------------- Tích vô hướng
NS = [(1e6, "$10^6$"), (1e7, "$10^7$"), (5e7, r"$5\cdot10^7$")]
rows = []
for lab, D in (("A", DA), ("B", DB)):
    for i, (n, nm) in enumerate(NS):
        best = max((r for r in D if r["n"] == n), key=lambda r: r["gflops"])
        rows.append(" & ".join([lab if i == 0 else "", nm, vn(1000 * dot(D, n, "seq")["compute_median_s"], 2)]
                    + [vn(dot(D, n, "par", p)["speedup"], 2) for p in (2, 4, 8, 12)]
                    + [vn(best["gflops"], 1), vn(best["gflops"] * 8, 0)]))
    if lab == "A":
        rows.append(r"\addlinespace")
table("dot", "dot", "Tích vô hướng: speedup và băng thông trên hai máy", "llrrrrrrr",
      r"Máy & $n$ & \ma{seq} (ms) & $S_2$ & $S_4$ & $S_8$ & $S_{12}$ & GFLOP/s & GB/s", rows,
      r"Hai cột cuối là giá trị cao nhất trong mọi cấu hình. Băng thông suy từ 16 byte đọc cho mỗi phần tử (2 phép tính), tức GB/s $= 8\,\times$ GFLOP/s.")

for lab, D in (("a", DA), ("b", DB)):
    rows = []
    for i, (n, nm) in enumerate(NS):
        if i:
            rows.append(r"\addlinespace")
        for j, (m, p) in enumerate([("seq", 1)] + [("par", p) for p in TH]):
            r = dot(D, n, m, p)
            rows.append(" & ".join([nm if j == 0 else "", M[m], str(p), vn(1000 * r["init_median_s"], 1)]
                        + [vn(1000 * r[k], 2) for k in ("compute_median_s", "compute_min_s", "compute_max_s", "compute_iqr_s", "compute_std_s")]
                        + [vn(r["speedup"], 2), vn(r["efficiency"], 2)]))
    table(f"dot-{lab}", f"dot{lab}", f"Tích vô hướng: số liệu chi tiết trên máy {lab.upper()}", "llrrrrrrrrr",
          r"$n$ & Chế độ & $p$ & Khởi tạo & Tính & Nhỏ nhất & Lớn nhất & IQR & Std & $S_p$ & $E_p$", rows,
          r"Thời gian tính bằng mili giây, 5 lượt đo mỗi cấu hình. \emph{Tính} là trung vị; \emph{Khởi tạo} là thời gian sinh hai vector.", r"\footnotesize")

# ---------------------------------------------------------------- Phụ lục C
out = [r"""\chapter{Số liệu đầy đủ của các cấu hình}\label{pl:solieu}
Các bảng dưới đây sinh tự động từ \maurl{results/ultra7-155h/summary_search.csv} (máy A, 164 cấu hình) và \maurl{results/summary_search.csv} (máy B, 218 cấu hình). Mỗi cấu hình có 5 lượt đo thời gian tổng. $T$ là trung vị, Std là độ lệch chuẩn, $S$ và $E$ là speedup và efficiency tổng so với bản tuần tự cùng máy và cùng dữ liệu. $T$, giá trị nhỏ nhất, lớn nhất, IQR và Std tính bằng mili giây; $C$ tính bằng KiB; RAM là bộ nhớ đỉnh, tính bằng MiB.

\begingroup\linespread{1}\footnotesize\setlength{\tabcolsep}{0pt}\renewcommand{\arraystretch}{0.94}
"""]
H = r"Chế độ & $C$ & $p$ & $T$ & Nhỏ nhất & Lớn nhất & IQR & Std & $S$ & $E$ & RAM \\"
for lab, D, total in (("A", A, 164), ("B", B, 218)):
    assert len(D) == total
    for ds, n, name in SETS:
        for mib in sorted({r["file_mib"] for r in D if r["dataset"] == ds and r["num_patterns"] == n}):
            g = [r for r in D if r["dataset"] == ds and r["num_patterns"] == n and r["file_mib"] == mib]
            g.sort(key=lambda r: (("seq", "par", "stream").index(r["mode"]), r["chunk_bytes"], r["threads"]))
            cap = f"Máy {lab}: {name.split(',')[0]} {mib:.0f} MiB, {n} mẫu"
            out.append(r"\begin{longtable}{@{\extracolsep{\fill}}lrrrrrrrrrr@{}}" "\n"
                       rf"\caption{{{cap}}}\\ \toprule {H} \midrule\endfirsthead" "\n"
                       rf"\multicolumn{{11}}{{@{{}}l}}{{\emph{{{cap} (tiếp theo)}}}}\\ \toprule {H} \midrule\endhead" "\n"
                       r"\bottomrule\endfoot")
            prev = None
            for r in g:
                key = (r["mode"], r["chunk_bytes"])
                if prev and key != prev:
                    out.append(r"\addlinespace[2pt]")
                prev = key
                out.append(" & ".join([M[r["mode"]], "--" if r["mode"] == "seq" else f"{r['chunk_bytes']/1024:.0f}", f"{r['threads']:.0f}"]
                           + [vn(1000 * r[k], 2) for k in ("total_median_s", "total_min_s", "total_max_s", "total_iqr_s", "total_std_s")]
                           + [vn(r["speedup_total"], 2), vn(r["efficiency_total"], 2), vn(r["peak_mem_mib"], 0)]) + r" \\")
            out.append(r"\end{longtable}")
out.append(r"\endgroup")
write("phuluc/phuluc-c.tex", "\n".join(out) + "\n")

# ================================================================ Biểu đồ
BLUE, ORANGE, AQUA, INK, MUTED = "#257de0", "#f47230", "#00b894", "#191919", "#666666"
plt.rcParams.update({"font.family": "Times New Roman", "font.size": 10, "mathtext.fontset": "cm", "pdf.fonttype": 42,
                     "axes.spines.top": False, "axes.spines.right": False, "axes.edgecolor": "#9c9c9c", "axes.labelcolor": INK,
                     "axes.titlesize": 10.5, "axes.titleweight": "bold", "axes.titlelocation": "left", "axes.grid": True,
                     "axes.axisbelow": True, "grid.color": "#e6e6e6", "grid.linewidth": 0.6, "xtick.color": MUTED, "ytick.color": MUTED,
                     "lines.linewidth": 1.7, "lines.markersize": 5.5, "lines.markeredgecolor": "white", "lines.markeredgewidth": 0.7,
                     "legend.frameon": False, "legend.fontsize": 9.5})
COMMA = FuncFormatter(lambda v, _: f"{v:g}".replace(".", ","))
W = 6.3


def save(fig, name, top=0.88):
    fig.tight_layout(rect=(0, 0, 1, top), w_pad=2)
    fig.savefig(HERE / "hinh" / f"{name}.pdf", metadata={"CreationDate": None})
    plt.close(fig)


def leg(fig, ax, ncol=4):
    h, l = ax.get_legend_handles_labels()
    fig.legend(h, l, loc="upper center", ncol=ncol, columnspacing=1.6, handlelength=1.8)


def threads(ax, ylab):
    ax.set_xticks(TH); ax.set_xlabel("Số luồng"); ax.set_ylabel(ylab); ax.yaxis.set_major_formatter(COMMA); ax.set_ylim(bottom=0)


SER = [("par", "speedup_search", "efficiency_search", "par, phần tìm", AQUA, "s", "--"),
       ("par", "speedup_total", "efficiency_total", "par, tổng", BLUE, "o", "-"),
       ("stream", "speedup_total", "efficiency_total", "stream, tổng", ORANGE, "D", "-")]

fig, ax = plt.subplots(1, 2, figsize=(W, 3.1))
for i, ref in ((0, TH), (1, [1] * 5)):
    ax[i].plot(TH, ref, color="#9c9c9c", ls=":", lw=1.2, marker="", label="lý tưởng")
    for m, s_, e_, lab, col, mk, ls in SER:
        ax[i].plot(TH, [get(A, m, p)[(s_, e_)[i]] for p in TH], color=col, marker=mk, ls=ls, label=lab)
threads(ax[0], "Speedup"); threads(ax[1], "Efficiency")
ax[0].set_title("(a) Speedup"); ax[1].set_title("(b) Efficiency")
leg(fig, ax[0]); save(fig, "speedup-a", 0.91)

fig, ax = plt.subplots(figsize=(W, 3.0))
w = 0.38
for i, p in enumerate(TH):
    a, t = get(A, "par", p), get(A, "stream", p)
    k = dict(edgecolor="white", linewidth=1)
    ax.bar(i - w / 2, a["io_median_s"], w, color=ORANGE, label="par: đọc tệp" if i == 0 else None, **k)
    ax.bar(i - w / 2, a["search_median_s"], w, bottom=a["io_median_s"], color=BLUE, label="par: tìm" if i == 0 else None, **k)
    ax.bar(i + w / 2, t["total_median_s"], w, color=AQUA, label="stream: đọc và tìm" if i == 0 else None, **k)
    ax.text(i - w / 2, a["io_median_s"] + a["search_median_s"] + .01, vn(a["total_median_s"], 2), ha="center", fontsize=9, color=INK)
    ax.text(i + w / 2, t["total_median_s"] + .01, vn(t["total_median_s"], 2), ha="center", fontsize=9, color=INK)
ax.set_xticks(range(5), TH); ax.set_xlabel("Số luồng"); ax.set_ylabel("Thời gian (s)"); ax.yaxis.set_major_formatter(COMMA); ax.grid(axis="x", visible=False)
leg(fig, ax); save(fig, "doc-tep-a", 0.92)

CH = [64, 256, 1024, 4096]
fig, ax = plt.subplots(1, 2, figsize=(W, 2.9), sharey=True)
for i, m in enumerate(("par", "stream")):
    for p, col, mk in ((4, BLUE, "o"), (8, ORANGE, "D"), (12, AQUA, "s")):
        ax[i].plot(range(4), [get(A, m, p, c * 1024)["total_median_s"] for c in CH], color=col, marker=mk, label=f"{p} luồng")
    ax[i].set_xticks(range(4), ["64 KiB", "256 KiB", "1 MiB", "4 MiB"]); ax[i].set_xlabel("Kích thước khối"); ax[i].yaxis.set_major_formatter(COMMA)
    ax[i].set_title(f"({'ab'[i]}) Chế độ {m}"); ax[i].set_ylim(bottom=0)
ax[0].set_ylabel("Thời gian tổng (s)")
leg(fig, ax[0]); save(fig, "khoi-a", 0.92)

fig, ax = plt.subplots(figsize=(W, 3.0))
SZ = [1, 10, 50, 200]
for m, p, lab, col, mk in (("seq", 1, "seq", INK, "^"), ("par", 12, "par, 12 luồng", BLUE, "o"), ("stream", 12, "stream, 12 luồng", ORANGE, "D")):
    r = [get(A, m, p, mib=x) for x in SZ]
    y = [q["total_median_s"] * 1000 for q in r]
    ax.errorbar(SZ, y, yerr=[[v - q["total_min_s"] * 1000 for v, q in zip(y, r)], [q["total_max_s"] * 1000 - v for v, q in zip(y, r)]],
                color=col, marker=mk, capsize=2.5, elinewidth=0.9, label=lab)
ax.set_xscale("log"); ax.set_yscale("log"); ax.set_xticks(SZ, SZ); ax.xaxis.set_minor_locator(NullLocator())
ax.set_yticks([1, 10, 100, 1000], ["1", "10", "100", "1000"])
ax.set_xlabel("Kích thước dữ liệu (MiB, thang log)"); ax.set_ylabel("Thời gian tổng (ms, thang log)")
leg(fig, ax); save(fig, "kichthuoc-a", 0.92)

fig, axs = plt.subplots(2, 2, figsize=(W, 4.9), sharex=True, sharey=True)
for i, (ds, n, name) in enumerate(SETS[1:]):
    a = axs.flat[i]
    a.plot(TH, TH, color="#9c9c9c", ls=":", lw=1.2, label="lý tưởng")
    for m, s_, e_, lab, col, mk, ls in SER[1:]:
        a.plot(TH, [get(B, m, p, ds=ds, np=n)[s_] for p in TH], color=col, marker=mk, ls=ls, label=lab)
    threads(a, "Speedup" if i % 2 == 0 else ""); a.set_xlabel("Số luồng" if i > 1 else ""); a.set_title(f"({'abcd'[i]}) {name}")
leg(fig, axs[0, 0]); save(fig, "speedup-b", 0.95)

fig, ax = plt.subplots(1, 2, figsize=(W, 3.0), sharey=True)
for i, (m, t) in enumerate((("par", "(a) par, tổng"), ("stream", "(b) stream, tổng"))):
    ax[i].plot(TH, TH, color="#9c9c9c", ls=":", lw=1.2, label="lý tưởng")
    for D, lab, col, mk in ((A, "máy A (Ultra 7 155H)", BLUE, "o"), (B, "máy B (i5-12450HX)", ORANGE, "D")):
        ax[i].plot(TH, [get(D, m, p)["speedup_total"] for p in TH], color=col, marker=mk, label=lab)
    threads(ax[i], "Speedup" if i == 0 else ""); ax[i].set_title(t)
leg(fig, ax[0]); save(fig, "haimay", 0.92)

fig, ax = plt.subplots(1, 2, figsize=(W, 2.9), sharey=True)
for i, (D, t) in enumerate(((DA, "(a) Máy A"), (DB, "(b) Máy B"))):
    for (n, _), lab, col, mk in zip(NS, ("$n = 10^6$", "$n = 10^7$", r"$n = 5\cdot 10^7$"), (BLUE, ORANGE, AQUA), "oDs"):
        ax[i].plot(TH, [dot(D, n, "par", p)["speedup"] for p in TH], color=col, marker=mk, label=lab)
    threads(ax[i], "Speedup" if i == 0 else ""); ax[i].set_title(t)
leg(fig, ax[0]); save(fig, "dot", 0.92)
print("Đã sinh", len(list((HERE / 'hinh').glob('*.pdf'))), "biểu đồ")
