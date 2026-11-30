#!/usr/bin/env python3
"""Bind a ledger feature to its Spec Kit directory (MG-005): create dir, feature.json, plan/tasks templates.
Usage: python scripts/speckit_feature.py MG-002"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main() -> int:
    fid = sys.argv[1]
    led = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    f = next(x for x in led["features"] if x["id"] == fid)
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
    print("bound", f["spec_path"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
