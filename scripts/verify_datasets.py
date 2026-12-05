"""Audit corpus hashes and compare every oracle offset with streaming search."""
from __future__ import annotations

import argparse
import codecs
import hashlib
import json
import struct
import time
from pathlib import Path

from download_datasets import DATA, ROOT, fingerprint, save_json


def streaming_matches(path, pattern, block_size):
    """Emit each overlapping match once, including patterns longer than a block."""
    if not pattern:
        raise ValueError("Empty patterns have no defined workload semantics")
    tail, consumed = b"", 0
    overlap = len(pattern) - 1
    with path.open("rb") as f:
        while block := f.read(block_size):
            window = tail + block
            base = consumed - len(tail)
            offset = window.find(pattern)
            while offset >= 0:
                absolute = base + offset
                # A previous block already emitted a match ending at/before consumed.
                if absolute + len(pattern) > consumed:
                    yield absolute
                offset = window.find(pattern, offset + 1)
            consumed += len(block)
            tail = window[-overlap:] if overlap else b""


def check_positions(path, pattern, block_size, expected):
    # Directly compare all offsets rather than only counts or a sampled subset.
    truth_path = ROOT / expected["positions_path"]
    if truth_path.stat().st_size != expected["positions_bytes"]:
        raise AssertionError(f"Wrong positions file size: {truth_path}")
    if fingerprint(truth_path)["sha256"] != expected["positions_sha256"]:
        raise AssertionError(f"Wrong positions checksum: {truth_path}")
    count = 0
    with truth_path.open("rb") as oracle:
        for position in streaming_matches(path, pattern, block_size):
            raw = oracle.read(8)
            if len(raw) != 8 or position != struct.unpack("<Q", raw)[0]:
                raise AssertionError(f"Offset mismatch for {expected['pattern_id']} at #{count}: {position}")
            count += 1
        if oracle.read(1) or count != expected["count"]:
            raise AssertionError(f"Missing matches for {expected['pattern_id']}")
    return count


def check_utf8(path):
    decoder = codecs.getincrementaldecoder("utf-8")("strict")
    with path.open("rb") as f:
        while block := f.read(1024 * 1024 + 7):
            decoder.decode(block, final=False)
    decoder.decode(b"", final=True)


def fixtures():
    spec = json.loads((DATA / "fixtures" / "cases.json").read_text(encoding="utf-8"))
    checks = 0
    for case in spec["cases"]:
        path = DATA / "fixtures" / case["file"]
        pattern = bytes.fromhex(case["pattern_hex"])
        # This is also an independent, small full-read correctness baseline.
        text, positions, offset = path.read_bytes(), [], 0
        while (offset := text.find(pattern, offset)) >= 0:
            positions.append(offset)
            offset += 1
        if positions != case["expected"]:
            raise AssertionError(f"Fixture expected offsets incorrect: {case}")
        for size in [1, 2, 3, 7, 64, 4096]:
            if list(streaming_matches(path, pattern, size)) != positions:
                raise AssertionError(f"Fixture streaming mismatch, chunk {size}")
            checks += 1
    return checks


def check_plantings():
    spec = json.loads((DATA / "metadata" / "synthetic_plantings.json").read_text(encoding="utf-8"))
    pool = json.loads((DATA / "patterns" / "boundary_stress.json").read_text(encoding="utf-8"))["patterns"]
    by_label = {p["label"]: p for p in pool}
    path = ROOT / spec["path"]
    with path.open("rb") as f:
        for record in spec["plantings"]:
            pattern = bytes.fromhex(by_label[record["label"]]["hex"])
            f.seek(record["offset"])
            if f.read(len(pattern)) != pattern:
                raise AssertionError("Planted marker differs from declared bytes")
    truth = json.loads((DATA / "ground_truth" / "boundary_stress.json").read_text(encoding="utf-8"))
    truth_by_label = {p["label"]: p for p in truth["patterns"]}
    for value, offsets in spec["known_overlap_offsets"].items():
        record = truth_by_label["overlapping_" + value]
        if record["count"] != len(offsets) or record["first_offsets"] != offsets:
            raise AssertionError("Known overlap oracle incorrect")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ids", nargs="+", help="Optional dataset IDs")
    parser.add_argument("--block-bytes", type=int, default=1024 * 1024)
    args = parser.parse_args()
    if args.block_bytes <= 0:
        parser.error("block size must be positive")
    started = time.perf_counter()
    manifest = json.loads((DATA / "benchmark_manifest.json").read_text(encoding="utf-8"))
    entries = manifest["datasets"]
    if args.ids:
        unknown = set(args.ids) - {e["id"] for e in entries}
        if unknown:
            parser.error(f"Unknown IDs: {sorted(unknown)}")
        entries = [e for e in entries if e["id"] in args.ids]
    fixture_checks = fixtures()
    check_plantings()
    reports = []
    for entry in entries:
        path = ROOT / entry["path"]
        print(f"VERIFY {entry['id']}", flush=True)
        info = fingerprint(path)
        if info["sha256"] != entry["sha256"] or info["bytes"] != entry["bytes"]:
            raise AssertionError(f"Dataset hash mismatch: {entry['id']}")
        utf8 = "not_required_for_byte_corpus"
        if entry["id"] in {"enwik9", "vietnamese1m", "boundary_stress"}:
            check_utf8(path)
            utf8 = "strict_utf8_pass"
        pool = json.loads((DATA / "patterns" / (entry["id"] + ".json")).read_text(encoding="utf-8"))
        if pool["dataset_sha256"] != entry["sha256"]:
            raise AssertionError("Pattern pool bound to a different dataset")
        patterns = {p["id"]: p for p in pool["patterns"]}
        if len(patterns) != 1000 or len({p['hex'] for p in patterns.values()}) != 1000:
            raise AssertionError("Expected 1000 unique patterns")
        for count in [1, 10, 100, 1000]:
            ids = pool["workloads"][str(count)]
            if len(ids) != count or len(set(ids)) != count or any(i not in patterns for i in ids):
                raise AssertionError("Workload IDs/count incorrect")
        with path.open("rb") as f:
            for record in patterns.values():
                value = bytes.fromhex(record["hex"])
                if not value or len(value) != record["byte_length"]:
                    raise AssertionError("Pattern byte length incorrect")
                if record["text_utf8"] is not None and record["text_utf8"].encode() != value:
                    raise AssertionError("Pattern hex/text disagree")
                if "sampled_offset" in record:
                    f.seek(record["sampled_offset"])
                    if f.read(len(value)) != value:
                        raise AssertionError("Sampled pattern is not at claimed offset")
                if "boundary_byte" in record:
                    start = record.get("sampled_offset", record.get("planted_offset"))
                    boundary = record["boundary_byte"]
                    if record["crosses_boundary"] != (start < boundary < start + len(value)):
                        raise AssertionError("Declared boundary-crossing property incorrect")
                    if record["label"].startswith("utf8_split_"):
                        if value[boundary - start] & 0xC0 != 0x80:
                            raise AssertionError("Expected boundary inside a UTF-8 character")
        truth = json.loads((DATA / "ground_truth" / (entry["id"] + ".json")).read_text(encoding="utf-8"))
        if truth["dataset_sha256"] != entry["sha256"]:
            raise AssertionError("Oracle bound to a different corpus")
        sizes = [args.block_bytes]
        if entry["id"] == "boundary_stress" and 65536 not in sizes:
            sizes.append(65536)
        total_matches = 0
        for block_size in sizes:
            for expected in truth["patterns"]:
                value = bytes.fromhex(patterns[expected["pattern_id"]]["hex"])
                total_matches += check_positions(path, value, block_size, expected)
        reports.append({"id": entry["id"], "status": "PASS", "bytes": info["bytes"],
                        "sha256": info["sha256"], "utf8": utf8, "workload_patterns": 1000,
                        "oracle_patterns": len(truth["patterns"]), "block_sizes_verified": sizes,
                        "offsets_compared": total_matches})
        print(f"PASS {entry['id']}: {len(truth['patterns'])} oracle patterns; {total_matches:,} offsets compared", flush=True)
    report = {"status": "PASS", "fixture_checks": fixture_checks, "planted_markers": "PASS",
              "elapsed_seconds": round(time.perf_counter() - started, 3), "datasets": reports,
              "scope": "Dataset integrity and correctness oracles; not timing evidence for KMP, Rabin-Karp, Aho-Corasick or parallel speedup"}
    output = DATA / "verification_report.json" if not args.ids else DATA / "metadata" / "verification_subset.json"
    save_json(output, report)
    print(f"PASS: {len(reports)} corpora; {fixture_checks} fixture/block-size checks; {report['elapsed_seconds']}s", flush=True)


if __name__ == "__main__":
    main()
