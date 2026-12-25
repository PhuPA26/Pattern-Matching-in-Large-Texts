"""Điền số liệu thực nghiệm vào slide-chu-de-7-ban-sua/so_lieu.tex từ results/summary_*.csv.

    python scripts/fill_slide_numbers.py [--results results/ultra7-155h] [--dataset english200] [--chunk 1M] [--patterns 1]

Chỉ thay các macro số liệu (không đụng tới tên thành viên, GVHD, mã lớp, link repo).
Slide chỉ dùng số liệu của MỘT máy: thư mục --results (summary_*.csv và charts/ do plot_results.py sinh).
Biểu đồ cũ trong slide-chu-de-7-ban-sua/charts/ bị xóa trước khi chép, để không lẫn biểu đồ máy khác.
"""
from __future__ import annotations

import argparse
import csv
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SLIDE = ROOT / "slide-chu-de-7-ban-sua"
UNITS = {"K": 1024, "M": 1024 ** 2, "G": 1024 ** 3}


def parse_size(s: str) -> int:
    s = s.strip().upper().removesuffix("IB").removesuffix("B")
    return int(float(s[:-1]) * UNITS[s[-1]]) if s[-1] in UNITS else int(s)


def num(x: float, digits: int = 3) -> str:
    """Số kiểu Việt Nam cho LaTeX: dấu phẩy thập phân trong ngoặc nhọn."""
    return f"{x:.{digits}f}".replace(".", "{,}")


def human_chunk(b: int) -> str:
    for unit, k in (("M", 1024 ** 2), ("K", 1024)):
        if b % k == 0:
            return f"{b // k}\\,{unit}iB"
    return str(b)


def read(path: Path) -> list[dict]:
    with path.open(encoding="utf-8") as f:
        return list(csv.DictReader(f))


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8")
    ap = argparse.ArgumentParser()
    ap.add_argument("--results", default="results/ultra7-155h", help="thư mục kết quả của máy dùng cho slide")
    ap.add_argument("--dataset", default="english200")
    ap.add_argument("--chunk", default="1M")
    ap.add_argument("--patterns", type=int, default=1)
    args = ap.parse_args()
    chunk = parse_size(args.chunk)
    res = ROOT / args.results

    rows = [r for r in read(res / "summary_search.csv")
            if r["dataset"] == args.dataset and int(r["num_patterns"]) == args.patterns and r["impl"] == "real"]
    if not rows:
        raise SystemExit(f"Không có dòng nào cho {args.dataset}, {args.patterns} mẫu trong summary_search.csv")
    bad = [r for r in rows if "fail" in r["verified"]]
    if bad:
        raise SystemExit(f"{len(bad)} cấu hình có kết quả SAI so với đáp án, không điền slide.")
    size = max(int(r["file_bytes"]) for r in rows)
    big = [r for r in rows if int(r["file_bytes"]) == size]

    def get(mode: str, threads: int = 1, chk: int = 0) -> dict:
        for r in big:
            if r["mode"] == mode and int(r["threads"]) == threads and int(r["chunk_bytes"]) == chk:
                return r
        raise SystemExit(f"Thiếu cấu hình {mode} p={threads} C={chk} cho tệp {size} byte")

    f = lambda r, k: float(r[k])  # noqa: E731
    seq = get("seq")
    vals: dict[str, str] = {
        "TepMB": num(size / 1024 ** 2, 0),
        "KhoiC": human_chunk(chunk),
        "DS": args.dataset,
        "NP": str(args.patterns),
        "SeqIO": num(f(seq, "io_median_s")),
        "SeqSearch": num(f(seq, "search_median_s")),
        "SeqTotal": num(f(seq, "total_median_s")),
    }
    names = {2: "Two", 4: "Four", 8: "Eight", 12: "Twelve"}
    best = None
    for p, w in names.items():
        par, st = get("par", p, chunk), get("stream", p, chunk)
        vals[f"ParSearch{w}"] = num(f(par, "search_median_s"))
        vals[f"ParTotal{w}"] = num(f(par, "total_median_s"))
        vals[f"StrTotal{w}"] = num(f(st, "total_median_s"))
        vals[f"SpSearch{w}"] = num(f(par, "speedup_search"), 2)
        vals[f"EfSearch{w}"] = num(f(par, "efficiency_search"), 2)
        vals[f"SpStr{w}"] = num(f(st, "speedup_total"), 2)
        for r in (par, st):
            if best is None or f(r, "total_median_s") < f(best, "total_median_s"):
                best = r
    vals["DoPhanTan"] = f"IQR {num(f(best, 'total_iqr_s'), 4)}, std {num(f(best, 'total_std_s'), 4)}"
    # Kết luận: cấu hình nhanh nhất trên MỌI cỡ khối (bảng ở trang KMP chỉ dùng --chunk).
    top = min((r for r in big if r["mode"] != "seq"), key=lambda r: f(r, "total_median_s"))
    vals["KetLuanSpeedup"] = (f"{num(f(top, 'speedup_total'), 2)}$\\times$ (\\code{{{top['mode']}}}, "
                              f"{top['threads']} luồng, khối {human_chunk(int(top['chunk_bytes']))}, tổng thời gian)")

    # Kích thước khối tốt nhất: stream, số luồng nhiều nhất, tệp lớn nhất.
    pmax = max(int(r["threads"]) for r in big if r["mode"] == "stream")
    cands = [r for r in big if r["mode"] == "stream" and int(r["threads"]) == pmax]
    bc = min(cands, key=lambda r: f(r, "total_median_s"))
    multi_chunk = len({r["chunk_bytes"] for r in cands}) > 1
    vals["KetLuanChunk"] = (f"{human_chunk(int(bc['chunk_bytes']))} (\\code{{stream}}, {pmax} luồng)" if multi_chunk
                            else "\\fillin[chưa đo nhiều cỡ khối]")
    vals["AmdahlF"] = num(f(seq, "io_median_s") / f(seq, "total_median_s"), 2)
    par12 = get("par", 12, chunk)
    vals["KMPRate"] = num(size * args.patterns / f(par12, "search_median_s") / 1e9, 1)
    vals["MergePct"] = num(100 * f(par12, "impl_merge_median_s") / f(par12, "search_median_s"), 0)

    dots = read(res / "summary_dot.csv")
    nmax = max(int(r["n"]) for r in dots)
    dbig = {(r["mode"], int(r["threads"])): r for r in dots if int(r["n"]) == nmax}
    vals["DotN"] = f"{nmax / 1e6:g}" + "\\cdot 10^6"
    vals["DotSeq"] = num(f(dbig[("seq", 1)], "compute_median_s"), 4)
    for p, w in ((2, "Two"), (4, "Four"), (8, "Eight")):
        vals[f"DotSp{w}"] = num(f(dbig[("par", p)], "speedup"), 2)
    # Số cho phần phân tích dưới biểu đồ (trang cỡ khối và trang kích thước dữ liệu), 12 luồng.
    def opt(fn) -> str:  # cấu hình chưa đo thì để ô đỏ
        try:
            return fn()
        except (KeyError, StopIteration, SystemExit):
            return "\\fillin[chưa đo]"

    def stream_at(mib: int) -> dict:
        return next(r for r in rows if r["mode"] == "stream" and int(r["threads"]) == 12
                    and int(r["chunk_bytes"]) == chunk and int(r["file_bytes"]) == mib * UNITS["M"])

    st12 = get("stream", 12, chunk)
    vals["SpParTotalTwelve"] = num(f(par12, "speedup_total"), 2)
    vals["MemPar"], vals["MemStr"] = num(f(par12, "peak_mem_mib"), 0), num(f(st12, "peak_mem_mib"), 0)
    vals["SpChunkBest"] = num(f(bc, "speedup_total"), 2)
    for w, c in (("Small", 64 * UNITS["K"]), ("Large", 4 * UNITS["M"])):  # chậm hơn cỡ khối tốt nhất bao nhiêu %
        vals[f"Chunk{w}Pct"] = opt(lambda: num(
            100 * (f(get("stream", pmax, c), "total_median_s") / f(bc, "total_median_s") - 1), 0))
    for w, mib in (("One", 1), ("Ten", 10), ("Fifty", 50)):
        vals[f"SpSize{w}"] = opt(lambda: num(f(stream_at(mib), "speedup_total"), 2))
    vals["DotSpTwelve"] = opt(lambda: num(f(dbig[("par", 12)], "speedup"), 2))
    for w, key in (("Seq", ("seq", 1)), ("Par", ("par", 12))):  # GB/s: mỗi phần tử đọc 16 byte
        vals[f"DotBw{w}"] = opt(lambda: num(16 * nmax / f(dbig[key], "compute_median_s") / 1e9, 0))
    err = max(f(r, "max_rel_err") for r in dots)
    mant, exp = f"{err:.1e}".split("e")
    vals["DotRelErr"] = f"${mant.replace('.', '{,}')}\\cdot 10^{{{int(exp)}}}$"

    tex = SLIDE / "so_lieu.tex"
    with tex.open(encoding="utf-8", newline="") as fh:  # giữ nguyên kiểu xuống dòng của tệp
        s = fh.read()
    eol = "\r\n" if "\r\n" in s else "\n"
    for name, v in vals.items():
        lines = s.split(eol)
        pat = re.compile(r"(\\newcommand\{\\" + name + r"\})\{(?:[^{}]|\{[^{}]*\})*\}")
        hit = False
        for i, line in enumerate(lines):
            if line.lstrip().startswith("%"):  # bỏ qua dòng chú thích (có ví dụ \newcommand)
                continue
            if pat.search(line):
                lines[i] = pat.sub(lambda m: m.group(1) + "{" + v + "}", line, count=1)
                hit = True
                break
        s = eol.join(lines)
        if not hit:
            s += f"\\newcommand{{\\{name}}}{{{v}}}{eol}"
    with tex.open("w", encoding="utf-8", newline="") as fh:
        fh.write(s)

    (SLIDE / "charts").mkdir(exist_ok=True)
    for old in (SLIDE / "charts").glob("*.png"):
        old.unlink()
    # Biểu đồ chỉ có một điểm đo thì vô nghĩa: không đưa vào slide.
    tag = f"{args.dataset}_p{args.patterns}.png"
    skip = set() if multi_chunk else {f"time_vs_chunk_{tag}"}
    if len({r["file_bytes"] for r in rows}) < 2:
        skip.add(f"time_vs_size_{tag}")
    n = 0
    for png in (res / "charts").glob("*.png"):
        if png.name in skip:
            continue
        shutil.copy2(png, SLIDE / "charts" / png.name)
        n += 1
    for k, v in vals.items():
        print(f"{k:16s} {v}")
    print(f"Đã chép {n} biểu đồ vào {SLIDE / 'charts'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
