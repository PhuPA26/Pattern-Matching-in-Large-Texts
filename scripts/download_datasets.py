"""Download official corpora; Python 3.10+, standard library only."""
from __future__ import annotations

import argparse
import concurrent.futures
import gzip
import hashlib
import json
import shutil
import tarfile
import time
import urllib.request
import zipfile
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"
BUFFER = 4 * 1024 * 1024


def save_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_suffix(path.suffix + ".part")
    temp.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    temp.replace(path)


def fingerprint(path):
    sha, md5 = hashlib.sha256(), hashlib.md5()
    size = 0
    with path.open("rb") as f:
        while block := f.read(BUFFER):
            sha.update(block)
            md5.update(block)
            size += len(block)
    return {"bytes": size, "sha256": sha.hexdigest(), "md5": md5.hexdigest()}


def download(url, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        return
    partial = target.with_suffix(target.suffix + ".part")
    for attempt in range(1, 5):
        try:
            offset = partial.stat().st_size if partial.exists() else 0
            headers = {"User-Agent": "TTSS-coursework-dataset/1.0", "Accept-Encoding": "identity"}
            if offset:
                headers["Range"] = f"bytes={offset}-"
            request = urllib.request.Request(url, headers=headers)
            with urllib.request.urlopen(request, timeout=90) as response:
                append = offset > 0 and response.status == 206
                if append and not response.headers.get("Content-Range", "").startswith(f"bytes {offset}-"):
                    raise ValueError("Server returned a different byte range")
                if not append:
                    offset = 0
                length = response.headers.get("Content-Length")
                expected = offset + int(length) if length else None
                current, last_log = offset, time.monotonic()
                with partial.open("ab" if append else "wb") as f:
                    while block := response.read(1024 * 1024):
                        f.write(block)
                        current += len(block)
                        if time.monotonic() - last_log >= 15:
                            print(f"DOWNLOAD {target.name}: {current / 1e6:.1f} / {(expected or 0) / 1e6:.1f} MB", flush=True)
                            last_log = time.monotonic()
                if expected is not None and current != expected:
                    raise ValueError(f"Incomplete download: {current} != {expected}")
            partial.replace(target)
            print(f"DOWNLOADED {target.name}: {target.stat().st_size:,} bytes", flush=True)
            return
        except Exception as error:
            print(f"RETRY {attempt}/4 {target.name}: {error}", flush=True)
            if attempt == 4:
                raise
            time.sleep(min(attempt * 2, 8))


def extract(entry, archive, output):
    partial = output.with_suffix(output.suffix + ".part")
    records = None
    if entry["format"] == "zip":
        with zipfile.ZipFile(archive) as z, z.open(entry["member"]) as src, partial.open("wb") as dst:
            shutil.copyfileobj(src, dst, BUFFER)  # also validates the member CRC
    elif entry["format"] == "gzip":
        with gzip.open(archive, "rb") as src, partial.open("wb") as dst:
            shutil.copyfileobj(src, dst, BUFFER)  # consume EOF to validate gzip CRC
    else:
        found, records = False, 0
        # Never extract archive paths to the filesystem. Read selected members only.
        with gzip.open(archive, "rb") as unzipped:
            with tarfile.open(fileobj=unzipped, mode="r|") as tar:
                for member in tar:
                    if not member.isfile():
                        continue
                    name = Path(member.name).name
                    if name == entry["member_suffix"]:
                        if found:
                            raise ValueError("Duplicate sentences member")
                        found = True
                        with tar.extractfile(member) as src, partial.open("wb") as dst:
                            for line in src:
                                index, sep, sentence = line.partition(b"\t")
                                if not sep or not index.isdigit():
                                    raise ValueError("Unexpected Leipzig sentence record")
                                sentence.decode("utf-8", errors="strict")
                                dst.write(sentence)
                                records += 1
                    elif name.lower().startswith("readme") or name.lower().endswith((".pdf", ".license")):
                        if member.size <= 2 * 1024 * 1024:
                            metadata = DATA / "metadata" / "leipzig" / name
                            metadata.parent.mkdir(parents=True, exist_ok=True)
                            with tar.extractfile(member) as src:
                                metadata.write_bytes(src.read())
            while unzipped.read(BUFFER):  # consume trailing bytes; validate gzip EOF/CRC
                pass
        if not found:
            raise ValueError("Sentences member missing")
        if records != entry["expected_records"]:
            raise ValueError(f"Sentence count {records} != {entry['expected_records']}")
    info = fingerprint(partial)
    if entry.get("expected_bytes") is not None and info["bytes"] != entry["expected_bytes"]:
        raise ValueError(f"Wrong extracted size: {info['bytes']} != {entry['expected_bytes']}")
    if entry.get("expected_md5") and info["md5"] != entry["expected_md5"]:
        raise ValueError("Upstream MD5 mismatch")
    partial.replace(output)
    if records is not None:
        info["records"] = records
    return info


def fetch_one(entry):
    output = DATA / "corpora" / entry["output"]
    receipt_path = DATA / "metadata" / "downloads" / (entry["id"] + ".json")
    if output.exists() and receipt_path.exists():
        receipt = json.loads(receipt_path.read_text(encoding="utf-8"))
        info = fingerprint(output)
        if info["sha256"] == receipt["sha256"] and info["bytes"] == receipt["bytes"]:
            print(f"VERIFIED existing {entry['id']}", flush=True)
            return receipt
        raise ValueError(f"Existing dataset changed: {output}; refusing to overwrite")
    if output.exists():
        raise FileExistsError(f"Output exists without receipt: {output}")
    archive = DATA / "cache" / entry["archive"]
    download(entry["url"], archive)
    output.parent.mkdir(parents=True, exist_ok=True)
    print(f"EXTRACT {entry['id']}", flush=True)
    info = extract(entry, archive, output)
    receipt = {
        **entry, **info, "path": output.relative_to(ROOT).as_posix(),
        "archive_fingerprint": fingerprint(archive),
        "retrieved_at_utc": datetime.now(timezone.utc).isoformat(),
        "integrity": "CRC + output size + local SHA-256" + (" + published upstream MD5" if entry.get("expected_md5") else ""),
    }
    save_json(receipt_path, receipt)
    print(f"READY {entry['id']}: {info['bytes']:,} bytes, SHA256={info['sha256']}", flush=True)
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ids", nargs="+", help="Optional subset of IDs from data/catalog.json")
    parser.add_argument("--workers", type=int, default=3)
    args = parser.parse_args()
    catalog = json.loads((DATA / "catalog.json").read_text(encoding="utf-8"))
    entries = catalog["datasets"]
    if args.ids:
        unknown = set(args.ids) - {e["id"] for e in entries}
        if unknown:
            parser.error(f"Unknown dataset IDs: {sorted(unknown)}")
        entries = [e for e in entries if e["id"] in args.ids]
    if not 1 <= args.workers <= 7:
        parser.error("workers must be in 1..7")
    # Vietnamese archive includes auxiliary tables; budget extra extraction space.
    if shutil.disk_usage(ROOT).free < sum(e.get("expected_bytes", 400000000) for e in entries) + 2_000_000_000:
        raise OSError("Insufficient disk space; allow output size plus 2 GB cache/headroom")
    errors = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as pool:
        futures = {pool.submit(fetch_one, e): e["id"] for e in entries}
        for future in concurrent.futures.as_completed(futures):
            try:
                future.result()
            except Exception as error:
                errors.append((futures[future], str(error)))
                print(f"ERROR {futures[future]}: {error}", flush=True)
    receipts = []
    for entry in catalog["datasets"]:
        path = DATA / "metadata" / "downloads" / (entry["id"] + ".json")
        if path.exists():
            receipts.append(json.loads(path.read_text(encoding="utf-8")))
    save_json(DATA / "manifest.json", {"schema_version": 1, "datasets": receipts, "total_bytes": sum(r["bytes"] for r in receipts)})
    if errors:
        raise SystemExit(f"Downloads incomplete: {errors}")
    print(f"COMPLETE: {len(receipts)} real corpora, {sum(r['bytes'] for r in receipts):,} bytes", flush=True)


if __name__ == "__main__":
    main()
