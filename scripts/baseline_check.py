#!/usr/bin/env python3
"""MG-137 baseline-integrity check for the round-1 history (standard library only, run with `python -I`).

  freeze [--snapshot REV] [--force]     write ledger/baseline/round1-records.json from the snapshot ledger
  check  [--root DIR] [--no-git]        verify MG-001..MG-136 against the frozen digest (and the snapshot if readable)
                                        and re-hash every evidence file the historical records cite
  report [--check-stale]                write (or verify) docs/lab/engineering/rounds/round2/baseline.md and ledger/baseline/reconciliation.json

Exit codes: 0 ok, 1 integrity failure or stale report, 2 usage/IO error. Never modifies the ledger.
"""
import argparse
import hashlib
import json
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
HIST = [f"MG-{i:03d}" for i in range(1, 137)]
DIGEST_REL = Path("ledger/baseline/round1-records.json")
RECON_REL = Path("ledger/baseline/reconciliation.json")
REPORT_REL = Path("docs/lab/engineering/rounds/round2/baseline.md")
SUPERSEDED = [f"MG-{i:03d}" for i in range(69, 76)] + ["MG-128"]


def canon(rec: dict) -> bytes:
    return json.dumps(rec, sort_keys=True, ensure_ascii=False, separators=(",", ":")).encode("utf-8")


def sha(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def load_json(p: Path):
    return json.loads(p.read_text(encoding="utf-8"))


def git_ledger(rev: str):
    r = subprocess.run(["git", "show", f"{rev}:ledger/ledger.json"], cwd=REPO, capture_output=True)
    if r.returncode:  # revisions before the ledger/ move
        r = subprocess.run(["git", "show", f"{rev}:.autonomy/ledger.json"], cwd=REPO, capture_output=True)
    if r.returncode:
        return None
    return json.loads(r.stdout.decode("utf-8"))


def git_full(rev: str):
    r = subprocess.run(["git", "rev-parse", rev], cwd=REPO, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None


def cmd_freeze(a) -> int:
    out = (Path(a.root).resolve() if a.root else REPO) / DIGEST_REL
    if out.exists() and not a.force:
        print(f"refusing to overwrite {DIGEST_REL} (use --force deliberately)")
        return 2
    led, full = git_ledger(a.snapshot), git_full(a.snapshot)
    if led is None or full is None:
        print(f"snapshot {a.snapshot} is not readable from Git")
        return 2
    by = {f["id"]: f for f in led["features"]}
    if [f["id"] for f in led["features"]] != HIST:
        print("snapshot ledger does not contain exactly MG-001..MG-136")
        return 2
    d = {"schema": "midigenesis.baseline-digest", "version": 1, "snapshot": full, "count": len(HIST),
         "records": {i: sha(canon(by[i])) for i in HIST}}
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(d, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(f"froze {len(HIST)} records from {full}")
    return 0


def evidence_items(rec: dict):
    for c in rec.get("checks") or []:
        if c.get("log"):
            yield c["log"], c.get("log_sha256")
    for e in rec.get("evidence") or []:
        yield (e, None) if isinstance(e, str) else (e.get("path"), e.get("sha256"))
    for e in (rec.get("real_validation") or {}).get("evidence") or []:
        yield e.get("path"), e.get("sha256")


def cmd_check(a) -> int:
    t0 = time.monotonic()
    root = Path(a.root).resolve() if a.root else REPO
    try:
        led = load_json(root / "ledger" / "ledger.json")
        dig = load_json(root / DIGEST_REL)
    except (OSError, ValueError) as e:
        print(f"cannot read ledger or digest: {e}")
        return 2
    problems = []
    if dig.get("schema") != "midigenesis.baseline-digest" or set(dig.get("records", {})) != set(HIST):
        problems.append("DIGEST invalid schema or record set")
    base_rev = (led.get("round2") or {}).get("baseline_revision")
    if base_rev and dig.get("snapshot") != base_rev:
        problems.append(f"DIGEST snapshot {dig.get('snapshot')} != plan baseline {base_rev}")
    ids = [f["id"] for f in led["features"]]
    hist_ids = [i for i in ids if i in set(HIST)]
    if hist_ids != HIST:
        for i in HIST:
            n = hist_ids.count(i)
            if n != 1:
                problems.append(f"HISTORY {i} {'missing' if n == 0 else 'duplicated'}")
    if ids[:136] != HIST:
        problems.append("HISTORY order: MG-001..MG-136 must be the first 136 records")
    by = {}
    for f in led["features"]:
        by.setdefault(f["id"], f)
    snap = None if a.no_git else git_ledger(dig.get("snapshot", ""))
    snap_by = {f["id"]: f for f in snap["features"]} if snap else {}
    checked = absent = mismatched = 0
    for i in HIST:
        rec = by.get(i)
        if rec is None:
            continue
        if sha(canon(rec)) != dig.get("records", {}).get(i):
            fields = sorted(k for k in set(rec) | set(snap_by.get(i, {})) if snap_by and rec.get(k) != snap_by[i].get(k))
            problems.append(f"HISTORY {i} {','.join(fields) if fields else 'record differs from frozen digest'}")
        for path, want in evidence_items(rec):
            if not path:
                continue
            rel = path.replace("\\", "/")
            p = root / "out" / "evidence" / rel[len(".autonomy/evidence/"):] if rel.startswith(".autonomy/evidence/") \
                else root / path
            checked += 1
            if not p.is_file():
                absent += 1  # local evidence not available (out/evidence/ is never committed): not a problem
            elif want and sha(p.read_bytes()) != want:
                mismatched += 1
                problems.append(f"EVIDENCE-HASH {path}")
    for p in problems:
        print(p)
    unchanged = sum(1 for i in HIST if i in by and sha(canon(by[i])) == dig.get("records", {}).get(i))
    git_note = "snapshot comparison skipped (--no-git)" if a.no_git else (
        "snapshot comparison ok" if snap else "snapshot unreadable: digest-only verification")
    print(f"{unchanged}/136 historical records unchanged; evidence {checked} checked, {absent} not available locally, "
          f"{mismatched} mismatched; {git_note}; {time.monotonic() - t0:.2f}s")
    return 1 if problems else 0


def build_report(led: dict):
    by = {f["id"]: f for f in led["features"]}
    hist = [by[i] for i in HIST if i in by]
    states = {}
    for f in hist:
        states[f["state"]] = states.get(f["state"], 0) + 1
    active = [f["id"] for f in led["features"] if 137 <= int(f["id"].split("-")[1]) <= 301]
    nums = [int(i.split("-")[1]) for i in active]
    data = {
        "historical": {"count": len(hist), "by_state": dict(sorted(states.items())),
                       "snapshot": (led.get("round2") or {}).get("baseline_revision"),
                       "archived_plan": (led.get("round2") or {}).get("historical_plan")},
        "blocked": [{"id": f["id"], "name": f["name"], "blocker": f.get("blocker"), "next_action": f.get("next_action")}
                    for f in hist if f["state"] == "blocked"],
        "superseded_in_scope": [{"id": i, "name": by[i]["name"], "state": by[i]["state"]} for i in SUPERSEDED if i in by],
        "real_validation": [{"id": f["id"], "state": f["real_validation"]["state"], "scope": f["real_validation"].get("scope"),
                             "note": f["real_validation"].get("note")}
                            for f in hist if (f.get("real_validation") or {}).get("state") in ("pending", "blocked")],
        "active": {"first": active[0] if active else None, "last": active[-1] if active else None, "count": len(active),
                   "contiguous": nums == list(range(137, 137 + len(nums)))},
    }
    md = ["# Round 2 baseline reconciliation (MG-137)", "",
          "Generated by `python -I scripts/baseline_check.py report`; do not edit by hand.",
          f"Round-1 history is frozen at snapshot `{data['historical']['snapshot']}` and verified by "
          "`python -I scripts/baseline_check.py check` (CTest `governance.baseline_integrity`). "
          f"The archived round-1 plan is [{data['historical']['archived_plan']}](../archive/autocreator-round1.md).", "",
          "## Historical features (MG-001..MG-136)", "",
          "| State | Count |", "|---|---|"] + [f"| {k} | {v} |" for k, v in data["historical"]["by_state"].items()] + [
          "", "## Owner holds: blocked historical features", "", "| ID | Feature | Blocker | Owner action |", "|---|---|---|---|"]
    cell = lambda s: (s or "").replace("|", "/").replace("\n", " ")
    md += [f"| {b['id']} | {b['name']} | {cell(b['blocker'])} | {cell(b['next_action'])} |" for b in data["blocked"]]
    md += ["", "## Superseded in active scope (historical state unchanged)", "",
           "Round 2 removes specialized neural-model scope; these records stay as historical observations.", "",
           "| ID | Feature | Historical state |", "|---|---|---|"]
    md += [f"| {s['id']} | {s['name']} | {s['state']} |" for s in data["superseded_in_scope"]]
    md += ["", "## Real-validation sub-gates still open", "", "| ID | State | Scope | Note |", "|---|---|---|---|"]
    md += [f"| {r['id']} | {r['state']} | {cell(r['scope'])} | {cell(r['note'])} |" for r in data["real_validation"]]
    ac = data["active"]
    md += ["", "## Active round-2 scope", "",
           f"{ac['count']} active IDs, {ac['first']}..{ac['last']}, contiguous: {'yes' if ac['contiguous'] else 'NO'}.", ""]
    return data, "\n".join(md)


def cmd_report(a) -> int:
    base = Path(a.root).resolve() if a.root else REPO
    led = load_json(base / "ledger" / "ledger.json")
    data, md = build_report(led)
    js = json.dumps(data, indent=2, sort_keys=True, ensure_ascii=False) + "\n"
    if a.check_stale:
        cur_md = (base / REPORT_REL).read_text(encoding="utf-8") if (base / REPORT_REL).exists() else None
        cur_js = (base / RECON_REL).read_text(encoding="utf-8") if (base / RECON_REL).exists() else None
        # read_text() already maps CRLF to LF; drop any stray CR so checkout conversion never looks stale.
        norm = lambda t: t.replace("\r", "") if t is not None else None
        if norm(cur_md) != md or norm(cur_js) != js:
            print("STALE reconciliation report: run `python -I scripts/baseline_check.py report`")
            return 1
        print("reconciliation report current")
        return 0
    (base / REPORT_REL).parent.mkdir(parents=True, exist_ok=True)
    (base / REPORT_REL).write_text(md, encoding="utf-8", newline="\n")
    (base / RECON_REL).write_text(js, encoding="utf-8", newline="\n")
    print(f"wrote {REPORT_REL} and {RECON_REL}")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    f = sub.add_parser("freeze")
    f.add_argument("--snapshot", default="6de8bf2")
    f.add_argument("--force", action="store_true")
    f.add_argument("--root")
    c = sub.add_parser("check")
    c.add_argument("--root")
    c.add_argument("--no-git", action="store_true")
    r = sub.add_parser("report")
    r.add_argument("--check-stale", action="store_true")
    r.add_argument("--root")
    a = ap.parse_args()
    return {"freeze": cmd_freeze, "check": cmd_check, "report": cmd_report}[a.cmd](a)


if __name__ == "__main__":
    sys.exit(main())
