#!/usr/bin/env python3
"""MG-297 round-2 evidence map: maps every feature ID MG-137..MG-301 to the evidence present in the repository.

Usage: python -I scripts/evidence_map.py check [--release] [--root REPO] [--ledger PATH] [--out JSON] [--md MD]

Evidence for an ID (read-only; the ledger is never written):
  * ledger `evidence[]` paths and `checks[].log` paths that exist (a recorded `log_sha256` must match the file);
  * a non-empty `.autonomy/evidence/<ID>/` directory.
The spec directory is listed but does not count as evidence on its own. A batch gate recorded under one ID
counts for every ID whose ledger record names it.

Problems: `missing-path <p>`, `hash-mismatch <p>`, `passed-without-evidence`, `not-in-ledger`, and in release
mode also `unmapped` and `not-passed <state>`.
Default mode fails only on missing/mismatched evidence of passed features and on IDs absent from the ledger;
release mode (final run after every merge) also fails on any unmapped or not-passed ID.
Exit 0 OK, 1 problems (one "ERROR <id>: <problem>" line each), 2 ledger unreadable.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

IDS = [f"MG-{n:03d}" for n in range(137, 302)]


def _sha256(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def build_map(root: Path, ledger: dict, release: bool) -> dict:
    by_id = {f.get("id"): f for f in ledger.get("features", [])}
    hash_cache: dict[str, str] = {}
    entries, unmapped, broken = [], [], []
    for fid in IDS:
        f = by_id.get(fid)
        problems: list[str] = []
        evidence: list[str] = []
        state = f.get("state", "unknown") if f else "absent"
        spec = None
        if f is None:
            problems.append("not-in-ledger")
        else:
            sp = f.get("spec_path")
            if sp and (root / sp).is_dir():
                spec = sp
            recorded = [(c.get("log"), c.get("log_sha256")) for c in f.get("checks", []) if c.get("log")]
            recorded += [(e, None) for e in f.get("evidence", []) if isinstance(e, str)]
            for rel, digest in recorded:
                p = root / rel
                if not p.is_file():
                    problems.append(f"missing-path {rel}")
                    continue
                if digest:
                    if rel not in hash_cache:
                        hash_cache[rel] = _sha256(p)
                    if hash_cache[rel] != digest.lower():
                        problems.append(f"hash-mismatch {rel}")
                        continue
                if rel not in evidence:
                    evidence.append(rel)
        edir_rel = f".autonomy/evidence/{fid}"
        edir = root / edir_rel
        evidence_dir = edir_rel if edir.is_dir() and any(p.is_file() for p in edir.rglob("*")) else None
        mapped = bool(evidence or evidence_dir)
        if state == "pass" and not mapped:
            problems.append("passed-without-evidence")
        if not mapped:
            unmapped.append(fid)
        if release:
            if not mapped and "passed-without-evidence" not in problems:
                problems.append("unmapped")
            if f is not None and state != "pass":
                problems.append(f"not-passed {state}")
        # In default mode a not-yet-passed feature's stale paths are reported but do not fail the check.
        failing = [p for p in problems if release or state == "pass" or p == "not-in-ledger"]
        if failing:
            broken.append(fid)
        entries.append({"id": fid, "state": state, "spec_dir": spec, "evidence": evidence, "evidence_dir": evidence_dir,
                        "mapped": mapped, "problems": problems, "failing": bool(failing)})
    return {"schema": "midigenesis.evidence-map", "version": 1, "mode": "release" if release else "default",
            "features": entries,
            "summary": {"total": len(IDS), "mapped": len(IDS) - len(unmapped), "unmapped": unmapped, "broken": broken,
                        "ok": not broken}}


def to_markdown(m: dict) -> str:
    s = m["summary"]
    lines = ["# Round-2 evidence map (MG-137..MG-301)", "",
             f"Mode: {m['mode']}. Mapped {s['mapped']}/{s['total']}; unmapped {len(s['unmapped'])}; "
             f"failing {len(s['broken'])}. Verdict: {'OK' if s['ok'] else 'FAILED'}.", "",
             "| ID | State | Evidence | Problems |", "|----|-------|----------|----------|"]
    for e in m["features"]:
        ev = []
        if e["evidence_dir"]:
            ev.append(e["evidence_dir"] + "/")
        ev += [p for p in e["evidence"] if p.endswith("manifest.json")][:2]
        if not ev and e["evidence"]:
            ev.append(e["evidence"][0])
        lines.append(f"| {e['id']} | {e['state']} | {'<br>'.join(ev) or '**unmapped**'} | {'; '.join(e['problems'])} |")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description="Round-2 evidence map (MG-297)")
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("--release", action="store_true")
    c.add_argument("--root", default=str(Path(__file__).resolve().parent.parent))
    c.add_argument("--ledger")
    c.add_argument("--out")
    c.add_argument("--md")
    a = ap.parse_args()
    root = Path(a.root).resolve()
    ledger_path = Path(a.ledger) if a.ledger else root / ".autonomy" / "ledger.json"
    try:
        ledger = json.loads(ledger_path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"evidence map: ledger unreadable ({type(e).__name__})")
        return 2
    m = build_map(root, ledger, a.release)
    if a.out:
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).write_text(json.dumps(m, indent=2) + "\n", encoding="utf-8")
    if a.md:
        Path(a.md).parent.mkdir(parents=True, exist_ok=True)
        Path(a.md).write_text(to_markdown(m), encoding="utf-8")
    for e in m["features"]:
        if e["failing"]:
            for p in e["problems"]:
                print(f"ERROR {e['id']}: {p}")
    s = m["summary"]
    if s["unmapped"]:
        print("unmapped:", ", ".join(s["unmapped"]))
    if not s["ok"]:
        print(f"evidence map: FAILED ({s['mapped']}/{s['total']} mapped, {len(s['unmapped'])} unmapped, "
              f"{len(s['broken'])} failing)")
        return 1
    print(f"evidence map: OK ({s['mapped']}/{s['total']} mapped, {len(s['unmapped'])} unmapped)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
