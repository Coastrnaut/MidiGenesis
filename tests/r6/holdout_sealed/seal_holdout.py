#!/usr/bin/env python3
"""MG-649 (R6-245) seal helper: hash the shared holdout directory and write tests/fixtures/r6/holdout/sealed.sha256.

Checks the 30/30/12 file set, validates every sidecar against tests/fixtures/r6/brief-targets.schema.json, writes
the hash file in the contract format and prints a JSON verification summary for the authoring record. It never
copies, prints or commits holdout content. Standard library only; run with python -I.
"""
import argparse
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import check_holdout_sealed as chk  # noqa: E402


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--root", type=Path, default=None, help="holdout directory (default {main}/out/r6-holdout)")
    ap.add_argument("--out", type=Path, default=chk.REPO / chk.HASH_FILE)
    a = ap.parse_args(argv)
    root = a.root or (chk.main_checkout(chk.REPO) / "out" / "r6-holdout")
    files = sorted(p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file())
    entries = [(chk.sha256_bytes((root / rel).read_bytes()), rel) for rel in files]
    text = chk.render_hash_file(entries)
    parsed, set_hash, errors = chk.parse_hash_file(text)
    schema = json.loads((chk.REPO / chk.SCHEMA_FILE).read_text(encoding="utf-8"))
    valid = 0
    for rel in files:
        if rel.startswith("sidecars/"):
            doc = json.loads((root / rel).read_text(encoding="utf-8"))
            errs = chk.validate_sidecar(doc, schema, rel.split("/")[-1].split(".")[0])
            if errs:
                errors.append(f"{rel}: {errs}")
            else:
                valid += 1
    if errors:
        for e in errors:
            print("FAIL:", e)
        return 1
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_bytes(text.encode("utf-8"))
    re_errs, msg = chk.check_holdout_root(root, parsed, chk.REPO / chk.SCHEMA_FILE)
    summary = {"files_hashed": len(parsed), "mismatches": len(re_errs), "sidecars_valid": valid,
               "set_sha256": set_hash, "check": msg,
               "git_blob_ids": sorted(chk.git_blob_id((root / rel).read_bytes()) for rel in files)}
    print(json.dumps(summary, indent=2))
    return 1 if re_errs else 0


if __name__ == "__main__":
    sys.exit(main())
