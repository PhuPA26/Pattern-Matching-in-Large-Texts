"""Tổng hợp số liệu benchmark và vẽ biểu đồ — TV3.

Đọc các CSV thô do pts_bench / pts_bench_dot ghi, bỏ lượt khởi động (warmup),
tính median, min, max, Q1, Q3, IQR, độ lệch chuẩn, speedup và efficiency, rồi vẽ
biểu đồ PNG.

    python scripts/plot_results.py
    python scripts/plot_results.py --search "results/raw/search_runs_*.csv" --dot "results/raw/dot_runs_*.csv"

Đầu ra (mặc định trong results/):
    summary_search.csv, summary_dot.csv, charts/*.png

Chỉ cần numpy + matplotlib (không cần pandas).
Speedup = median(T_seq) / median(T_cấu hình), so trên CÙNG dataset, kích thước tệp, số mẫu
và CÙNG phạm vi đo (total_s với total_s, search_s với search_s).
"""

from __future__ import annotations

import argparse
import csv
import glob
import math
import statistics
import sys
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MIB = 1024 * 1024
WIDE = (6, 2.9)  # biểu đồ thấp và rộng: trên slide còn chỗ cho phần phân tích bên dưới


# ---------------------------------------------------------------------------
# Đọc và thống kê
# ---------------------------------------------------------------------------

def read_rows(pattern: str) -> list[dict]:
    rows = []
    for path in sorted(glob.glob(pattern)):
        with open(path, newline="", encoding="utf-8") as f:
            for row in csv.DictReader(f):
                row["_source"] = path
                rows.append(row)
    return rows


def fnum(value: str | None) -> float | None:
    if value is None or value == "":
        return None
    return float(value)


def stats(values: list[float]) -> dict:
    arr = np.array(values, dtype=float)
    q1, med, q3 = np.percentile(arr, [25, 50, 75])
    return {
        "n": len(values),
        "median": float(med),
        "min": float(arr.min()),
        "max": float(arr.max()),
        "q1": float(q1),
        "q3": float(q3),
        "iqr": float(q3 - q1),
        "mean": float(arr.mean()),
        "std": float(statistics.stdev(values)) if len(values) > 1 else 0.0,
    }


def median_of(rows: list[dict], key: str) -> float | None:
    vals = [fnum(r[key]) for r in rows if fnum(r.get(key)) is not None]
    return statistics.median(vals) if vals else None


def summarize_search(rows: list[dict]) -> list[dict]:
    groups: dict[tuple, list[dict]] = defaultdict(list)
    for r in rows:
        if r["warmup"] == "1":
            continue
        key = (r["dataset"], int(r["file_bytes"]), int(r["num_patterns"]), r["mode"], r["impl"],
               int(r["threads"]), int(r["chunk_bytes"]))
        groups[key].append(r)

    summary = []
    for key, grp in groups.items():
        dataset, file_bytes, num_patterns, mode, impl, threads, chunk = key
        total = stats([float(r["total_s"]) for r in grp])
        verified = sorted({r["verified"] for r in grp})
        summary.append({
            "dataset": dataset, "file_bytes": file_bytes, "file_mib": file_bytes / MIB,
            "num_patterns": num_patterns, "mode": mode, "impl": impl, "threads": threads,
            "chunk_bytes": chunk, "runs": total["n"],
            "total_median_s": total["median"], "total_min_s": total["min"], "total_max_s": total["max"],
            "total_q1_s": total["q1"], "total_q3_s": total["q3"], "total_iqr_s": total["iqr"],
            "total_std_s": total["std"],
            "io_median_s": median_of(grp, "io_s"), "search_median_s": median_of(grp, "search_s"),
            "impl_preprocess_median_s": median_of(grp, "impl_preprocess_s"),
            "impl_merge_median_s": median_of(grp, "impl_merge_s"),
            "throughput_mib_s": file_bytes * num_patterns / MIB / total["median"] if total["median"] > 0 else None,
            "peak_mem_mib": max(float(r["peak_mem_mib"]) for r in grp),
            "verified": "|".join(verified),
        })

    # Speedup / efficiency so với bản tuần tự cùng dataset, kích thước, số mẫu, impl.
    base = {(s["dataset"], s["file_bytes"], s["num_patterns"]): s for s in summary if s["mode"] == "seq"}
    for s in summary:
        b = base.get((s["dataset"], s["file_bytes"], s["num_patterns"]))
        s["speedup_total"] = b["total_median_s"] / s["total_median_s"] if b else None
        s["efficiency_total"] = s["speedup_total"] / s["threads"] if b else None
        # search_s của par/seq cùng phạm vi (không gồm đọc tệp). stream không tách được -> bỏ trống.
        if b and s["mode"] in ("seq", "par") and s["search_median_s"] and b["search_median_s"]:
            s["speedup_search"] = b["search_median_s"] / s["search_median_s"]
            s["efficiency_search"] = s["speedup_search"] / s["threads"]
        else:
            s["speedup_search"] = s["efficiency_search"] = None
    summary.sort(key=lambda s: (s["dataset"], s["num_patterns"], s["file_bytes"], s["mode"], s["chunk_bytes"],
                                s["threads"]))
    return summary


def summarize_dot(rows: list[dict]) -> list[dict]:
    groups: dict[tuple, list[dict]] = defaultdict(list)
    for r in rows:
        if r["warmup"] == "1":
            continue
        groups[(int(r["n"]), r["mode"], r["impl"], int(r["threads"]))].append(r)
    summary = []
    for (n, mode, impl, threads), grp in groups.items():
        st = stats([float(r["compute_s"]) for r in grp])
        summary.append({
            "n": n, "mode": mode, "impl": impl, "threads": threads, "runs": st["n"],
            "compute_median_s": st["median"], "compute_min_s": st["min"], "compute_max_s": st["max"],
            "compute_iqr_s": st["iqr"], "compute_std_s": st["std"],
            "init_median_s": median_of(grp, "init_s"),
            "max_rel_err": max(float(r["rel_err"]) for r in grp),
            "gflops": 2 * n / st["median"] / 1e9 if st["median"] > 0 else None,
        })
    base = {s["n"]: s for s in summary if s["mode"] == "seq"}
    for s in summary:
        b = base.get(s["n"])
        s["speedup"] = b["compute_median_s"] / s["compute_median_s"] if b else None
        s["efficiency"] = s["speedup"] / s["threads"] if b else None
    summary.sort(key=lambda s: (s["n"], s["mode"], s["threads"]))
    return summary


def write_csv(path: Path, rows: list[dict]) -> None:
    if not rows:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        for r in rows:
            writer.writerow({k: ("" if v is None else (f"{v:.6g}" if isinstance(v, float) else v))
                             for k, v in r.items()})
    print(f"Đã ghi {path}")


# ---------------------------------------------------------------------------
# Biểu đồ
# ---------------------------------------------------------------------------

def finish(fig, ax, path: Path, stub: bool) -> None:
    ax.grid(True, alpha=0.3)
    if stub:
        fig.text(0.5, 0.5, "STUB - KHÔNG DÙNG CHO BÁO CÁO", ha="center", va="center", fontsize=22,
                 color="red", alpha=0.25, rotation=25)
    fig.tight_layout()
    path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(path, dpi=150)
    plt.close(fig)
    print(f"Đã vẽ {path}")


def pick_chunk(rows: list[dict], preferred: int) -> int | None:
    chunks = sorted({s["chunk_bytes"] for s in rows if s["mode"] != "seq"})
    if not chunks:
        return None
    return preferred if preferred in chunks else chunks[len(chunks) // 2]


def fmt_bytes(b: int) -> str:
    for unit, size in (("GiB", 1 << 30), ("MiB", 1 << 20), ("KiB", 1 << 10)):
        if b >= size and b % size == 0:
            return f"{b // size} {unit}"
    return f"{b} B"


def plot_search(summary: list[dict], out: Path, preferred_chunk: int) -> None:
    by_ds: dict[tuple, list[dict]] = defaultdict(list)
    for s in summary:
        by_ds[(s["dataset"], s["num_patterns"])].append(s)

    for (dataset, num_patterns), rows in by_ds.items():
        tag = f"{dataset}_p{num_patterns}"
        stub = any(s["impl"] == "stub" for s in rows)
        chunk = pick_chunk(rows, preferred_chunk)
        sizes = sorted({s["file_bytes"] for s in rows})
        largest = sizes[-1]
        max_threads = max(s["threads"] for s in rows)

        def series(mode, threads=None, size=None, chk=None):
            return [s for s in rows if s["mode"] == mode
                    and (threads is None or s["threads"] == threads)
                    and (size is None or s["file_bytes"] == size)
                    and (chk is None or s["chunk_bytes"] == chk)]

        # 1) Thời gian theo kích thước dữ liệu
        fig, ax = plt.subplots(figsize=WIDE)
        for mode, thr, label in (("seq", 1, "Tuần tự"),
                                 ("par", max_threads, f"Song song RAM ({max_threads} luồng)"),
                                 ("stream", max_threads, f"Song song theo khối ({max_threads} luồng)")):
            pts = sorted(series(mode, thr, chk=None if mode == "seq" else chunk), key=lambda s: s["file_bytes"])
            if not pts:
                continue
            x = [s["file_mib"] for s in pts]
            y = [s["total_median_s"] for s in pts]
            err = [[s["total_median_s"] - s["total_min_s"] for s in pts],
                   [s["total_max_s"] - s["total_median_s"] for s in pts]]
            ax.errorbar(x, y, yerr=err, marker="o", capsize=3, label=label)
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_xlabel("Kích thước dữ liệu (MiB)")
        ax.set_ylabel("Thời gian tổng, median (s)")
        ax.set_title(f"{dataset}, {num_patterns} mẫu — thời gian theo kích thước (khối {fmt_bytes(chunk or 0)})")
        ax.legend()
        finish(fig, ax, out / f"time_vs_size_{tag}.png", stub)

        # 2, 3) Speedup và efficiency theo số luồng (tệp lớn nhất)
        for metric, ylabel, fname in (("speedup_total", "Speedup (thời gian tổng)", "speedup"),
                                      ("efficiency_total", "Efficiency (thời gian tổng)", "efficiency")):
            fig, ax = plt.subplots(figsize=(7, 4.5))
            threads_all = sorted({s["threads"] for s in rows if s["mode"] != "seq"})
            for mode, label in (("par", "Song song RAM"), ("stream", "Song song theo khối")):
                pts = sorted(series(mode, size=largest, chk=chunk), key=lambda s: s["threads"])
                pts = [s for s in pts if s[metric] is not None]
                if pts:
                    ax.plot([s["threads"] for s in pts], [s[metric] for s in pts], marker="o", label=label)
            if metric == "speedup_total":
                pts = sorted(series("par", size=largest, chk=chunk), key=lambda s: s["threads"])
                pts = [s for s in pts if s["speedup_search"] is not None]
                if pts:
                    ax.plot([s["threads"] for s in pts], [s["speedup_search"] for s in pts], marker="s",
                            linestyle="--", label="Song song RAM (chỉ phần tìm kiếm)")
                if threads_all:
                    ax.plot(threads_all, threads_all, color="gray", linestyle=":", label="Lý tưởng")
            else:
                ax.axhline(1.0, color="gray", linestyle=":")
            ax.set_xlabel("Số luồng")
            ax.set_ylabel(ylabel)
            ax.set_xticks(threads_all or [1])
            ax.set_title(f"{dataset}, {num_patterns} mẫu, {largest / MIB:.0f} MiB, khối {fmt_bytes(chunk or 0)}")
            ax.legend()
            finish(fig, ax, out / f"{fname}_vs_threads_{tag}.png", stub)

        # 4) Thời gian theo kích thước khối
        fig, ax = plt.subplots(figsize=WIDE)
        for mode, style in (("par", "-"), ("stream", "--")):
            for thr in sorted({s["threads"] for s in series(mode, size=largest)}):
                pts = sorted(series(mode, thr, size=largest), key=lambda s: s["chunk_bytes"])
                if len(pts) < 2:
                    continue
                ax.plot([s["chunk_bytes"] / 1024 for s in pts], [s["total_median_s"] for s in pts],
                        marker="o", linestyle=style, label=f"{'RAM' if mode == 'par' else 'theo khối'}, {thr} luồng")
        seq = series("seq", size=largest)
        if seq:
            ax.axhline(seq[0]["total_median_s"], color="black", linestyle=":", label="Tuần tự")
        ax.set_xscale("log", base=2)
        ax.set_xlabel("Kích thước khối (KiB)")
        ax.set_ylabel("Thời gian tổng, median (s)")
        ax.set_title(f"{dataset}, {num_patterns} mẫu, {largest / MIB:.0f} MiB — ảnh hưởng kích thước khối")
        ax.legend(fontsize=7.5, loc="center left", bbox_to_anchor=(1.01, 0.5))
        finish(fig, ax, out / f"time_vs_chunk_{tag}.png", stub)

        # 5) Đọc toàn bộ vs đọc theo khối (cột chồng: đọc tệp + tìm kiếm)
        threads_list = sorted({s["threads"] for s in series("par", size=largest, chk=chunk)} |
                              {s["threads"] for s in series("stream", size=largest, chk=chunk)})
        if threads_list:
            fig, ax = plt.subplots(figsize=WIDE)
            x = np.arange(len(threads_list))
            w = 0.38
            par = {s["threads"]: s for s in series("par", size=largest, chk=chunk)}
            st = {s["threads"]: s for s in series("stream", size=largest, chk=chunk)}
            io = [par[t]["io_median_s"] if t in par and par[t]["io_median_s"] else 0 for t in threads_list]
            se = [par[t]["search_median_s"] if t in par and par[t]["search_median_s"] else 0 for t in threads_list]
            ax.bar(x - w / 2, io, w, label="Đọc toàn bộ: đọc tệp")
            ax.bar(x - w / 2, se, w, bottom=io, label="Đọc toàn bộ: tìm kiếm")
            ax.bar(x + w / 2, [st[t]["total_median_s"] if t in st else 0 for t in threads_list], w,
                   label="Đọc theo khối: tổng")
            ax.set_xticks(x, [str(t) for t in threads_list])
            ax.set_xlabel("Số luồng")
            ax.set_ylabel("Thời gian, median (s)")
            ax.set_title(f"{dataset}, {largest / MIB:.0f} MiB — đọc toàn bộ vs theo khối ({fmt_bytes(chunk or 0)})")
            ax.legend(fontsize=8)
            finish(fig, ax, out / f"read_all_vs_stream_{tag}.png", stub)


def plot_dot(summary: list[dict], out: Path) -> None:
    if not summary:
        return
    stub = any(s["impl"] == "stub" for s in summary)
    ns = sorted({s["n"] for s in summary})
    threads_all = sorted({s["threads"] for s in summary if s["mode"] == "par"})

    fig, ax = plt.subplots(figsize=WIDE)
    for n in ns:
        pts = sorted([s for s in summary if s["n"] == n and s["mode"] == "par" and s["speedup"]],
                     key=lambda s: s["threads"])
        if pts:
            ax.plot([s["threads"] for s in pts], [s["speedup"] for s in pts], marker="o", label=f"n = {n:,}")
    if threads_all:
        ax.plot(threads_all, threads_all, color="gray", linestyle=":", label="Lý tưởng")
        ax.set_xticks(threads_all)
    ax.set_xlabel("Số luồng")
    ax.set_ylabel("Speedup (thời gian tính)")
    ax.set_title("Tích vô hướng — speedup theo số luồng")
    ax.legend()
    finish(fig, ax, out / "dot_speedup_vs_threads.png", stub)

    fig, ax = plt.subplots(figsize=(7, 4.5))
    for mode, thr in [("seq", 1)] + [("par", t) for t in threads_all]:
        pts = sorted([s for s in summary if s["mode"] == mode and s["threads"] == thr], key=lambda s: s["n"])
        if pts:
            ax.plot([s["n"] for s in pts], [s["compute_median_s"] for s in pts], marker="o",
                    label="Tuần tự" if mode == "seq" else f"Song song {thr} luồng")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("n (số phần tử)")
    ax.set_ylabel("Thời gian tính, median (s)")
    ax.set_title("Tích vô hướng — thời gian theo kích thước")
    ax.legend(fontsize=8)
    finish(fig, ax, out / "dot_time_vs_n.png", stub)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--search", default=str(ROOT / "results/raw/search_runs_*.csv"))
    ap.add_argument("--dot", default=str(ROOT / "results/raw/dot_runs_*.csv"))
    ap.add_argument("--out", default=str(ROOT / "results"))
    ap.add_argument("--chunk", default="1M", help="Kích thước khối dùng cho biểu đồ theo số luồng (vd 1M, 64K)")
    ap.add_argument("--allow-stub", action="store_true", help="Cho phép số liệu từ stub (chỉ để thử pipeline)")
    args = ap.parse_args()

    units = {"K": 1 << 10, "M": 1 << 20, "G": 1 << 30}
    chunk_s = args.chunk.upper()
    preferred_chunk = int(chunk_s[:-1]) * units[chunk_s[-1]] if chunk_s[-1] in units else int(chunk_s)
    out = Path(args.out)

    search_rows = read_rows(args.search)
    dot_rows = read_rows(args.dot)
    if not search_rows and not dot_rows:
        print("Không tìm thấy CSV nào. Chạy scripts/run_benchmark.ps1 trước.", file=sys.stderr)
        return 1

    for name, rows in (("search", search_rows), ("dot", dot_rows)):
        stub_rows = [r for r in rows if r.get("impl") == "stub"]
        if stub_rows and not args.allow_stub:
            print(f"Bỏ {len(stub_rows)} dòng {name} từ STUB (thêm --allow-stub để vẽ thử).", file=sys.stderr)
        bad = [r for r in rows if r.get("verified") in ("fail", "inconsistent")]
        if bad:
            print(f"CẢNH BÁO: {len(bad)} dòng {name} có kết quả sai/không nhất quán — kiểm tra trước khi báo cáo!",
                  file=sys.stderr)
    if not args.allow_stub:
        search_rows = [r for r in search_rows if r.get("impl") != "stub"]
        dot_rows = [r for r in dot_rows if r.get("impl") != "stub"]

    search_summary = summarize_search(search_rows) if search_rows else []
    dot_summary = summarize_dot(dot_rows) if dot_rows else []
    write_csv(out / "summary_search.csv", search_summary)
    write_csv(out / "summary_dot.csv", dot_summary)
    plot_search(search_summary, out / "charts", preferred_chunk)
    plot_dot(dot_summary, out / "charts")
    return 0


if __name__ == "__main__":
    sys.exit(main())
