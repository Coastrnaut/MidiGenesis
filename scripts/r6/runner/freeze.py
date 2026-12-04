"""MG-666 frozen-file writer and checker (add-only).

  python -I scripts/r6/runner/freeze.py --check [--root DIR]
  python -I scripts/r6/runner/freeze.py --write [--root DIR]

The frozen file records the registered sha256 of every experiment entry and of the claim-table rules. --write adds
new Index entries and records the rules hash once; it refuses (exit 7) to change a recorded value."""
import argparse
import json
import os
import sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from runner import EXIT_OK, EXIT_REFUSED, EXIT_USAGE, EXPERIMENTS, FROZEN, RULES, RUNNER_VERSION  # noqa: E402
from runner import entry as E  # noqa: E402

SCHEMA = "midigenesis.r6.runner_frozen.v1"


def default_root() -> Path:
    return Path(__file__).resolve().parents[3]


def rules_sha256(root: Path):
    p = root / RULES
    return E.sha256_text(E.normalised_text(p)) if p.is_file() else None


def read_frozen(root: Path):
    p = root / FROZEN
    if not p.is_file():
        return None
    return json.loads(p.read_text(encoding="utf-8"))


def write_json(path: Path, doc):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes((json.dumps(doc, indent=2, sort_keys=True) + "\n").encode("utf-8"))


def check(root: Path) -> list:
    """Problems: Index hash vs recomputed vs frozen per entry, rules hash vs frozen."""
    frozen = read_frozen(root)
    if frozen is None:
        return [f"{FROZEN} missing"]
    entries, idx = E.load(root, EXPERIMENTS)
    out = []
    for eid in sorted(set(idx) | set(entries), key=lambda s: int(s[1:])):
        e = entries.get(eid)
        if e is None:
            out.append(f"{eid}: in the Index but no entry text")
            continue
        if idx.get(eid) != e.sha256:
            out.append(f"{eid}: entry sha256 {e.sha256} != Index {idx.get(eid)}")
        if frozen.get("entries", {}).get(eid) != e.sha256:
            out.append(f"{eid}: entry sha256 {e.sha256} != frozen {frozen.get('entries', {}).get(eid)}")
    rules = frozen.get("claim_table_rules") or {}
    got = rules_sha256(root)
    if got is None:
        out.append(f"{RULES} missing")
    elif rules.get("sha256") != got:
        out.append(f"{RULES}: sha256 {got} != frozen {rules.get('sha256')}")
    return out


def write(root: Path) -> tuple:
    """(exit code, messages). Add-only."""
    frozen = read_frozen(root) or {"schema": SCHEMA, "runner_version": RUNNER_VERSION, "entries": {},
                                   "claim_table_rules": {"path": RULES, "sha256": None}}
    entries, idx = E.load(root, EXPERIMENTS)
    msgs = []
    for eid, e in entries.items():
        if idx.get(eid) != e.sha256:
            return EXIT_REFUSED, [f"{eid}: entry sha256 {e.sha256} != Index {idx.get(eid)}; not frozen"]
        old = frozen["entries"].get(eid)
        if old is not None and old != e.sha256:
            return EXIT_REFUSED, [f"{eid}: frozen hash {old} would change to {e.sha256}; refused (add-only)"]
        if old is None:
            frozen["entries"][eid] = e.sha256
            msgs.append(f"added {eid}")
    got = rules_sha256(root)
    rec = frozen.setdefault("claim_table_rules", {"path": RULES, "sha256": None})
    if got is not None:
        if rec.get("sha256") not in (None, got):
            return EXIT_REFUSED, [f"{RULES}: frozen hash {rec['sha256']} would change to {got}; refused (add-only)"]
        if rec.get("sha256") is None:
            rec["sha256"] = got
            msgs.append("recorded claim-table rules")
    rec["path"] = RULES
    frozen["schema"] = SCHEMA
    write_json(root / FROZEN, frozen)
    return EXIT_OK, msgs


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="freeze.py")
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--check", action="store_true")
    g.add_argument("--write", action="store_true")
    ap.add_argument("--root")
    try:
        a = ap.parse_args(argv)
    except SystemExit:
        return EXIT_USAGE
    root = Path(a.root).resolve() if a.root else default_root()
    if a.check:
        probs = check(root)
        for p in probs:
            print("error:", p)
        if probs:
            return EXIT_REFUSED
        print("frozen: OK")
        return EXIT_OK
    code, msgs = write(root)
    for m in msgs:
        print(m)
    return code


if __name__ == "__main__":
    sys.exit(main())
