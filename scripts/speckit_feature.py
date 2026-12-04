#!/usr/bin/env python3
"""Bind a ledger feature to its Spec Kit directory (MG-005): create dir, feature.json, plan/tasks templates.
Usage: python scripts/speckit_feature.py MG-002

MG-582: a feature that is planned but not yet in the ledger (a new round before the lead runs `ledger.py extend`) is
bound from its plan entry: the active autocreator.md (MG-644: the Round 6 plan), then the standalone round plans
docs/round*/round*-plan.md.
The spec directory is specs/NNN-<slug>, the same path the extend command writes into the ledger record. An ID that is
neither in the ledger nor in a plan is refused (exit 2); nothing is written.

MG-652 (RP-167 P2): the first bind writes {spec_dir}/started.json ({"id", "started_utc"}); a later bind keeps it. Agents
never write the ledger: `ledger.py set`/`record` copy that start time into the record when its started_utc is null."""
import datetime as dt
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADING = re.compile(r"^#### (MG-\d{3}) (?:—|-) (.+)$")
DEP = re.compile(r"^\*\*Dependency:\*\* ([^.]+)\. \*\*Spec slug:\*\* ([a-z0-9-]+)\. ")


def plan_files(root: Path) -> list:
    return [root / "docs/lab/engineering/autocreator.md", *sorted((root / "docs" / "lab" / "engineering" / "rounds").glob("round*/round*-plan.md"))]


def plan_entry(fid: str, root: Path = ROOT):
    """The plan entry for fid as a ledger-shaped dict (id, name, slug, spec_path), or None."""
    for p in plan_files(root):
        if not p.is_file():
            continue
        cur = None
        for line in p.read_text(encoding="utf-8").splitlines():
            m = HEADING.match(line)
            if m:
                cur = {"id": m.group(1), "name": m.group(2).strip()}
                continue
            m = DEP.match(line)
            if m and cur and cur["id"] == fid:
                return {**cur, "slug": m.group(2), "spec_path": f"specs/{int(fid[3:]):03d}-{m.group(2)}"}
    return None


def lookup(fid: str, root: Path = ROOT, ledger: Path | None = None):
    """(record, "ledger") from the ledger, else (plan entry or None, "plan")."""
    led = json.loads(Path(ledger or root / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    f = next((x for x in led["features"] if x["id"] == fid), None)
    return (f, "ledger") if f else (plan_entry(fid, root), "plan")


def write_started(spec_dir: Path, fid: str, existing: str | None = None) -> str:
    """Write {spec_dir}/started.json on the first bind only; returns the start time in effect."""
    path = Path(spec_dir) / "started.json"
    try:
        cur = json.loads(path.read_text(encoding="utf-8")).get("started_utc")
        if cur:
            return cur
    except (OSError, ValueError, AttributeError):
        pass
    value = existing or dt.datetime.now(dt.timezone.utc).replace(microsecond=0).isoformat()
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps({"id": fid, "started_utc": value}, indent=2) + "\n", encoding="utf-8")
    return value


def main() -> int:
    fid = sys.argv[1]
    f, source = lookup(fid)
    if f is None:
        print(f"unknown feature {fid}: not in the ledger or any plan", file=sys.stderr)
        return 2
    if source == "plan":
        print(f"{fid} is not in the ledger yet; binding from its plan entry ({f['spec_path']})")
    num = fid.split("-")[1]
    spec_dir = ROOT / f["spec_path"]
    py = [sys.executable, "-I"]
    if not (spec_dir / "spec.md").exists():
        r = subprocess.run(py + [".specify/scripts/python/create_new_feature.py", "--json", "--number", num,
                                 "--short-name", f["slug"], f"{fid} {f['name']}"], cwd=ROOT, capture_output=True, text=True)
        print(r.stdout.strip() or r.stderr.strip())
        if r.returncode:
            return r.returncode
    (ROOT / ".specify" / "feature.json").write_text(json.dumps({"feature_directory": f["spec_path"]}, indent=2) + "\n", encoding="utf-8")
    for script in ("setup_plan.py", "setup_tasks.py"):
        if script == "setup_plan.py" and (spec_dir / "plan.md").exists() and "[FEATURE]" not in (spec_dir / "plan.md").read_text(encoding="utf-8"):
            continue
        r = subprocess.run(py + [f".specify/scripts/python/{script}", "--json"], cwd=ROOT, capture_output=True, text=True)
        print(script, "exit", r.returncode)
    print("started_utc", write_started(spec_dir, fid, f.get("started_utc")))
    print("bound", f["spec_path"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
