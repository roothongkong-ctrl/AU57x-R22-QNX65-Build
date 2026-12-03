#!/usr/bin/env python3
"""Read-only CarPlay component comparison. Never executes or installs inputs.

Usage: python3 tools/wcp_component_compare.py STOCK_DIR CANDIDATE_DIR_OR_ZIP
Results describe scanned files, not runtime compatibility.
"""
import argparse
import hashlib
import json
import os
import pathlib
import re
import stat
import sys
import zipfile

ROLES = {
    "bluetooth": ("btstack", "bluetooth", "iap", "libbtwcp.so",
                  "libasimmxconnectivity_bluetooth_iapproxy.so"),
    "connection": ("connectionmanager", "smartphone_integrator"),
    "receiver": ("libairplay.so", "dio_manager", "wcp_receiver",
                 "wireless-receiver-exec", "libv75-transport.so"),
}
NAMES = {name for names in ROLES.values() for name in names}
MAX_SIZE = 64 * 1024 * 1024
MAX_SELECTED = 512


def entries(root):
    if root.is_dir():
        def on_error(error):
            raise error
        for base, dirs, files in os.walk(root, onerror=on_error, followlinks=False):
            dirs[:] = sorted(d for d in dirs if not d.startswith(".")
                             and not (pathlib.Path(base) / d).is_symlink())
            for name in sorted(NAMES.intersection(files)):
                path = pathlib.Path(base) / name
                info = path.lstat()
                if stat.S_ISREG(info.st_mode):
                    yield name, path.relative_to(root).as_posix(), info.st_size, path.open
    elif root.is_file():
        with zipfile.ZipFile(root) as archive:
            for member in archive.infolist():
                path = pathlib.PurePosixPath(member.filename)
                mode = member.external_attr >> 16
                if (member.is_dir() or path.name not in NAMES or path.is_absolute()
                        or ".." in path.parts or any(p.startswith(".") for p in path.parts)
                        or stat.S_ISLNK(mode)):
                    continue
                yield path.name, path.as_posix(), member.file_size, (
                    lambda _mode, m=member: archive.open(m))
    else:
        raise ValueError("input does not exist")


def scan(root):
    found, ignored, paths = {}, [], set()
    for index, (name, rel, size, open_input) in enumerate(entries(root), 1):
        if index > MAX_SELECTED or size > MAX_SIZE:
            raise ValueError("selected file count or size exceeds the limit")
        if rel in paths:
            raise ValueError("duplicate selected archive path")
        paths.add(rel)
        with open_input("rb") as stream:
            header = stream.read(4)
            if header != b"\x7fELF":
                ignored.append(rel)
                continue
            digest = hashlib.sha256(header)
            count = 4
            for chunk in iter(lambda: stream.read(65536), b""):
                count += len(chunk)
                if count > MAX_SIZE:
                    raise ValueError("selected file grew past the size limit")
                digest.update(chunk)
            if count != size:
                raise ValueError("selected file changed while reading")
        found.setdefault(name, []).append(
            {"path": rel, "sha256": digest.hexdigest(), "size": count})
    return found, sorted(ignored)


BASELINE_TABLE = "SD_ROOT/carplay/payload/wireless/native-baselines.tsv"


def file_status(samples, accepted):
    fingerprints = {entry["sha256"] for entry in samples}
    if not fingerprints:
        return "not_in_stock_sample"
    if len(fingerprints) > 1:
        return "ambiguous_stock_sample"
    return "matches_fingerprint" if fingerprints <= accepted else "different_fingerprint"


def compare_baselines(root, stock):
    """Recognize the published V3.2-style table, not arbitrary install scripts."""
    if root.is_dir():
        return None
    with zipfile.ZipFile(root) as archive:
        matches = [x for x in archive.infolist() if x.filename == BASELINE_TABLE]
        if not matches:
            return None
        if len(matches) != 1 or matches[0].file_size > 65536:
            raise ValueError("ambiguous or oversized baseline table")
        with archive.open(matches[0]) as stream:
            raw = stream.read(65537)
        if len(raw) > 65536:
            raise ValueError("oversized baseline table")
        report = {}
        for line in raw.decode("ascii").splitlines():
            if not line.strip():
                continue
            fields = line.split("\t")
            if len(fields) != 4:
                raise ValueError("invalid baseline row")
            label, bt, cm1, cm2 = fields
            if (not re.fullmatch(r"MU[0-9]{4}", label) or label in report
                    or any(not re.fullmatch(r"[0-9a-f]{64}", x) for x in (bt, cm1, cm2))):
                raise ValueError("invalid or repeated baseline row")
            report[label] = {
                "btstack": file_status(stock.get("btstack", []), {bt}),
                "connectionmanager": file_status(stock.get("connectionmanager", []),
                                                 {cm1, cm2}),
            }
        if not report:
            raise ValueError("empty baseline table")
        return report


def compare(stock_root, candidate_root):
    stock, skipped_stock = scan(stock_root)
    candidate, skipped_candidate = scan(candidate_root)
    rows = []
    for role, names in ROLES.items():
        for name in names:
            left, right = stock.get(name, []), candidate.get(name, [])
            left_hashes = {x["sha256"] for x in left}
            right_hashes = {x["sha256"] for x in right}
            if left and right:
                state = ("identical" if len(left_hashes) == 1 and left_hashes == right_hashes
                         else "same_name_different" if not (left_hashes & right_hashes)
                         else "ambiguous")
            elif left or right:
                state = "stock_only" if left else "candidate_only"
            else:
                state = "not_in_inputs"
            rows.append({"role": role, "name": name, "result": state,
                         "stock": sorted(left, key=lambda x: x["path"]),
                         "candidate": sorted(right, key=lambda x: x["path"])})
    return {"scope": "selected ELF files in supplied inputs only",
            "proves_wireless_compatibility": False, "rows": rows,
            "declared_baseline_comparison": compare_baselines(candidate_root, stock),
            "skipped_non_elf": {"stock": skipped_stock, "candidate": skipped_candidate}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock", type=pathlib.Path)
    parser.add_argument("candidate", type=pathlib.Path)
    args = parser.parse_args()
    try:
        report = compare(args.stock, args.candidate)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile) as error:
        print(f"comparison failed: {error}", file=sys.stderr)
        return 2
    print(json.dumps(report, indent=2, ensure_ascii=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
