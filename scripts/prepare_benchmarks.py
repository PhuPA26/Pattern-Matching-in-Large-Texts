"""Create reproducible pattern workloads, samples, boundary cases and exact oracles."""
from __future__ import annotations

import argparse
import array
import hashlib
import json
import mmap
import random
import sys
from pathlib import Path

from download_datasets import DATA, ROOT, fingerprint, save_json

SEED = 20261029
MIB = 1024 * 1024
FREQUENT = {
    "enwik9": [b"<title>", b" the ", b"Wikipedia"],
    "english200": [b" the ", b" and ", b"said"],
    "sources200": [b"#include", b"return", b"struct"],
    "dblp200": [b"<author>", b"<title>", b"</year>"],
    "dna200": [b"ACGTACGT", b"AAAAAAAA", b"GATTACA"],
    "proteins200": [b"LALALA", b"GGGG", b"MKT"],
    "vietnamese1m": [s.encode("utf-8") for s in ["Việt Nam", " thành phố ", "năm"]],
}


def pattern_record(pattern, label, **extra):
    try:
        text = pattern.decode("utf-8")
    except UnicodeDecodeError:
        text = None
    return {"label": label, "hex": pattern.hex(), "text_utf8": text,
            "byte_length": len(pattern), **extra}


def generate_synthetic():
    path = DATA / "corpora" / "boundary_stress.txt"
    path.parent.mkdir(parents=True, exist_ok=True)
    size = 64 * MIB + 65536
    rng = random.Random(SEED)
    alphabet = b"abcdefghijklmnopqrstuvwxyz "
    table = bytes(alphabet[i % len(alphabet)] for i in range(256))
    partial = path.with_suffix(".txt.part")
    with partial.open("wb") as f:
        remaining = size
        while remaining:
            block_size = min(MIB, remaining)
            f.write(rng.randbytes(block_size).translate(table))
            remaining -= block_size
    planted, patterns = [], []
    with partial.open("r+b") as f:
        def plant(offset, value, label, boundary=None):
            if not 0 <= offset <= size - len(value):
                raise ValueError("Plant outside corpus")
            for existing in planted:
                if offset < existing["offset"] + existing["bytes"] and existing["offset"] < offset + len(value):
                    raise ValueError("Plant regions overlap")
            f.seek(offset)
            f.write(value)
            planted.append({"offset": offset, "bytes": len(value), "label": label})
            record = pattern_record(value, label, planted_offset=offset, oracle=True)
            if boundary is not None:
                record["boundary_byte"] = boundary
                record["crosses_boundary"] = offset < boundary < offset + len(value)
            patterns.append(record)
        plant(0, b"@@TTSS_START@@", "start_of_file")
        end = b"@@TTSS_END@@"
        plant(size - len(end), end, "end_of_file")
        for block_size in [64, 4096, 65536, MIB, 4 * MIB, 16 * MIB]:
            value = f"@@B{block_size}_CROSS@@".encode()
            plant(block_size - 1, value, f"cross_{block_size}", block_size)
            value = f"@@B{block_size}_START@@".encode()
            plant(2 * block_size, value, f"starts_at_{block_size}", 2 * block_size)
            value = f"@@B{block_size}_END@@".encode()
            plant(3 * block_size - len(value), value, f"ends_at_{block_size}", 3 * block_size)
            prefix = f"@@UTF8_B{block_size}_".encode()
            value = prefix + "ế_tiếng Việt@@".encode("utf-8")
            # Use the fifth boundary for smaller groups to avoid collisions
            # between the 1 MiB, 4 MiB and 16 MiB marker families.
            utf8_boundary = (4 if block_size == 16 * MIB else 5) * block_size
            plant(utf8_boundary - len(prefix) - 1, value, f"utf8_split_{block_size}", utf8_boundary)
        plant(MIB + 128, b"ABABABA", "overlap_region")
        patterns.extend([
            pattern_record(b"ABA", "overlapping_ABA", oracle=True),
            pattern_record(b"ABABA", "overlapping_ABABA", oracle=True),
            pattern_record(b"BA", "suffix_BA", oracle=True),
        ])
        plant(2 * MIB + 128, b"@@LINE_A@@\r\n@@LINE_B@@", "crlf_across_lines")
        plant(3 * MIB + 128, "@@NFC_Tiếng Việt@@".encode(), "unicode_nfc")
        plant(3 * MIB + 256, "@@NFD_Tie\u0302\u0301ng Vie\u0323\u0302t@@".encode(), "unicode_nfd")
        long_pattern = b"A" * 65536 + b"B"
        plant(8 * MIB + 123, long_pattern, "longer_than_64KiB_chunk")
        patterns.extend([
            pattern_record(b"AAAAA", "dense_overlapping_matches", oracle=True),
            pattern_record(b"A" * 65536 + b"C", "long_near_miss", oracle=True),
            pattern_record(b"@@GUARANTEED_ABSENT@@", "absent", oracle=True),
        ])
    partial.replace(path)
    save_json(DATA / "metadata" / "synthetic_plantings.json", {
        "seed": SEED, "generator": "random.Random.randbytes with fixed 1 MiB calls, translated to lowercase ASCII; disjoint marker replacement",
        "path": path.relative_to(ROOT).as_posix(), "plantings": planted,
        "known_overlap_offsets": {"ABA": [MIB + 128, MIB + 130, MIB + 132], "ABABA": [MIB + 128, MIB + 130]},
        "note": "Synthetic diagnostic corpus, not a naturally collected dataset. No Unicode normalization or case folding."
    })
    return {"id": "boundary_stress", "path": path.relative_to(ROOT).as_posix(),
            "category": "synthetic_correctness", **fingerprint(path)}, patterns


def make_pool(entry, initial=None):
    path = ROOT / entry["path"]
    pool, seen = [], set()
    with path.open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as text:
        def add(value, label, oracle=False, **extra):
            if value and value not in seen:
                seen.add(value)
                pool.append(pattern_record(value, label, oracle=oracle, **extra))
        if initial:
            for record in initial:
                if bytes.fromhex(record["hex"]) not in seen:
                    seen.add(bytes.fromhex(record["hex"]))
                    pool.append(record)
        else:
            for value in FREQUENT[entry["id"]]:
                offset = text.find(value)
                if offset >= 0:
                    add(value, "natural_frequent_candidate", True, sampled_offset=offset)
            add(text[:32], "file_prefix", True, sampled_offset=0)
            add(text[-32:], "file_suffix", True, sampled_offset=len(text) - 32)
            for boundary in [4096, 65536, MIB, 4 * MIB, 16 * MIB, 64 * MIB]:
                if boundary + 33 < len(text):
                    offset = boundary - 31
                    add(text[offset:offset + 64], f"natural_boundary_{boundary}", True,
                        sampled_offset=offset, boundary_byte=boundary, crosses_boundary=True)
            offset = len(text) // 3
            for length in [16, 32, 64]:
                add(text[offset:offset + length], f"shared_prefix_{length}", True, sampled_offset=offset)
            negative = f"@@TTSS_ABSENT_{entry['id']}_20261029@@".encode()
            if text.find(negative) != -1:
                raise ValueError("Negative pattern unexpectedly present")
            add(negative, "absent", True)
        rng = random.Random(f"{SEED}:{entry['id']}")
        lengths = [4, 8, 16, 32, 64, 128, 256]
        while len(pool) < 1000:
            length = lengths[len(pool) % len(lengths)]
            offset = rng.randrange(0, len(text) - length + 1)
            add(text[offset:offset + length], "sampled", sampled_offset=offset)
    for index, record in enumerate(pool):
        record["id"] = f"p{index:04d}"
    save_json(DATA / "patterns" / (entry["id"] + ".json"), {
        "dataset_id": entry["id"], "dataset_sha256": entry["sha256"], "seed": SEED,
        "encoding": "hex is authoritative; text_utf8 is null for byte patterns that are not valid standalone UTF-8",
        "semantics": "nonempty, case-sensitive exact byte patterns; include overlapping matches",
        "patterns": pool,
        "workloads": {str(count): [p["id"] for p in pool[:count]] for count in [1, 10, 100, 1000]},
    })
    # One hex pattern per line is safe for C/C++ without a JSON parser.
    (DATA / "patterns" / (entry["id"] + ".hex.txt")).write_text(
        "\n".join(p["hex"] for p in pool) + "\n", encoding="ascii")
    return pool


def write_oracle(entry, pool):
    records = []
    outdir = DATA / "ground_truth" / "positions" / entry["id"]
    outdir.mkdir(parents=True, exist_ok=True)
    with (ROOT / entry["path"]).open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as text:
        for record in pool:
            if not record["oracle"]:
                continue
            value = bytes.fromhex(record["hex"])
            path = outdir / (record["id"] + ".u64")
            sha = hashlib.sha256()
            count, first, last = 0, [], []
            buffer = array.array("Q")
            with path.open("wb") as out:
                offset = text.find(value)
                while offset >= 0:
                    buffer.append(offset)
                    count += 1
                    if len(first) < 10:
                        first.append(offset)
                    last.append(offset)
                    if len(last) > 10:
                        last.pop(0)
                    if len(buffer) >= 65536:
                        if sys.byteorder != "little":
                            buffer.byteswap()
                        block = buffer.tobytes()
                        out.write(block)
                        sha.update(block)
                        buffer = array.array("Q")
                    offset = text.find(value, offset + 1)
                if sys.byteorder != "little":
                    buffer.byteswap()
                block = buffer.tobytes()
                out.write(block)
                sha.update(block)
            records.append({"pattern_id": record["id"], "label": record["label"],
                            "count": count, "first_offsets": first, "last_offsets": last,
                            "positions_path": path.relative_to(ROOT).as_posix(),
                            "positions_sha256": sha.hexdigest(), "positions_bytes": count * 8})
    save_json(DATA / "ground_truth" / (entry["id"] + ".json"), {
        "dataset_id": entry["id"], "dataset_sha256": entry["sha256"],
        "offset_format": "unsigned 64-bit little-endian; zero-based bytes; sorted; overlaps included",
        "reference": "Python mmap.find, advance start by 1 after each match; correctness oracle, not algorithm timing",
        "coverage": "Only patterns marked oracle=true; workload samples without this flag have no precomputed full oracle",
        "patterns": records,
    })
    return records


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ids", nargs="+", help="Prepare only selected downloaded datasets (plus synthetic)")
    args = parser.parse_args()
    manifest = json.loads((DATA / "manifest.json").read_text(encoding="utf-8"))
    entries = manifest["datasets"]
    if args.ids:
        unknown = set(args.ids) - {e["id"] for e in entries}
        if unknown:
            parser.error(f"Unknown IDs: {sorted(unknown)}")
        entries = [e for e in entries if e["id"] in args.ids]
    synthetic, initial = generate_synthetic()
    entries = entries + [synthetic]
    summary = []
    for entry in entries:
        print(f"PREPARE {entry['id']}", flush=True)
        pool = make_pool(entry, initial if entry["id"] == "boundary_stress" else None)
        truth = write_oracle(entry, pool)
        sample_path = DATA / "samples" / (entry["id"] + ".1MiB.txt")
        sample_path.parent.mkdir(parents=True, exist_ok=True)
        with (ROOT / entry["path"]).open("rb") as f:
            sample_path.write_bytes(f.read(MIB))
        summary.append({"id": entry["id"], "path": entry["path"], "bytes": entry["bytes"],
                        "sha256": entry["sha256"], "category": entry["category"],
                        "patterns": len(pool), "oracle_patterns": len(truth),
                        "oracle_matches": sum(r["count"] for r in truth)})
        print(f"READY {entry['id']}: {len(pool)} patterns; {len(truth)} complete oracles", flush=True)
    save_json(DATA / "benchmark_manifest.json", {"schema_version": 1, "seed": SEED,
        "datasets": summary, "total_bytes": sum(e["bytes"] for e in summary),
        "real_corpus_bytes": sum(e["bytes"] for e in summary if e["id"] != "boundary_stress"),
        "recommended_block_bytes": [4096, 65536, MIB, 4 * MIB, 16 * MIB, 64 * MIB],
        "recommended_workers": [1, 2, 4, 8], "workload_pattern_counts": [1, 10, 100, 1000]})
    fixture = DATA / "fixtures"
    fixture.mkdir(parents=True, exist_ok=True)
    (fixture / "empty.txt").write_bytes(b"")
    (fixture / "tiny.txt").write_bytes("ABABABA\nTiếng Việt\r\nAAAAA".encode())
    save_json(fixture / "cases.json", {"offset_unit": "byte, zero-based", "cases": [
        {"file": "tiny.txt", "pattern_hex": b"ABA".hex(), "expected": [0, 2, 4]},
        {"file": "tiny.txt", "pattern_hex": b"ABABA".hex(), "expected": [0, 2]},
        {"file": "tiny.txt", "pattern_hex": "Tiếng Việt".encode().hex(), "expected": [8]},
        {"file": "tiny.txt", "pattern_hex": b"AA".hex(), "expected": [24, 25, 26, 27]},
        {"file": "tiny.txt", "pattern_hex": b"ABSENT".hex(), "expected": []},
        {"file": "tiny.txt", "pattern_hex": (b"A" * 128).hex(), "expected": []},
        {"file": "empty.txt", "pattern_hex": b"A".hex(), "expected": []}
    ]})
    print(f"COMPLETE: {len(entries)} corpora, {sum(e['bytes'] for e in summary):,} bytes", flush=True)


if __name__ == "__main__":
    main()
