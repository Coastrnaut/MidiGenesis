#!/usr/bin/env python3
"""MG-142 hosted CI run evidence recorder (standard library + the owner's authenticated `gh` CLI).

  python -I scripts/ci_evidence.py record --run ID --commit SHA [--from-json FILE] [--out DIR]

Fetches `gh run view ID --json databaseId,headSha,status,conclusion,workflowName,url,jobs` (or reads FILE)
and writes DIR/ci-run-<id>.json. Refuses runs that are not completed, not successful, or whose commit differs
from --commit. Exit 0 recorded, 1 refused (`REFUSED <reason>`), 2 IO/gh/parse error. Never fabricates data.
"""
import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
FIELDS = "databaseId,headSha,status,conclusion,workflowName,url,jobs"


def fetch(run_id: str) -> str:
    r = subprocess.run(["gh", "run", "view", run_id, "--json", FIELDS], cwd=REPO, capture_output=True, text=True)
    if r.returncode:
        raise OSError(f"gh run view failed: {r.stderr.strip()[:300]}")
    return r.stdout


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    rec = sub.add_parser("record")
    rec.add_argument("--run", required=True)
    rec.add_argument("--commit", required=True)
    rec.add_argument("--from-json")
    rec.add_argument("--out", default=str(REPO / ".autonomy" / "evidence" / "MG-142"))
    a = ap.parse_args()
    try:
        raw = Path(a.from_json).read_text(encoding="utf-8") if a.from_json else fetch(a.run)
        d = json.loads(raw)
    except (OSError, ValueError) as e:
        print(f"ERROR {e}")
        return 2
    if d.get("status") != "completed":
        print(f"REFUSED in_progress (status={d.get('status')})")
        return 1
    if d.get("conclusion") != "success":
        print(f"REFUSED not_success (conclusion={d.get('conclusion')})")
        return 1
    if str(d.get("headSha", "")).lower() != a.commit.lower():
        print(f"REFUSED commit_mismatch (run {d.get('headSha')} != gated {a.commit})")
        return 1
    steps = [{"job": j.get("name"), "name": s.get("name"), "conclusion": s.get("conclusion")}
             for j in d.get("jobs", []) for s in j.get("steps", [])]
    ev = {"schema": "midigenesis.ci-run-evidence", "version": 1, "run_id": d.get("databaseId"),
          "head_sha": d.get("headSha"), "workflow": d.get("workflowName"), "status": d.get("status"),
          "conclusion": d.get("conclusion"), "url": d.get("url"), "steps": steps,
          "raw_sha256": hashlib.sha256(raw.encode("utf-8")).hexdigest(), "recorded_by": "scripts/ci_evidence.py"}
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    path = out / f"ci-run-{d.get('databaseId')}.json"
    path.write_text(json.dumps(ev, indent=2) + "\n", encoding="utf-8")
    print(f"recorded {path} ({len(steps)} steps, conclusion {ev['conclusion']})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
