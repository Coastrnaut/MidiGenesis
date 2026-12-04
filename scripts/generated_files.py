#!/usr/bin/env python3
"""MG-652 (R6-250, RP-167 P4): generated files are regenerated after a merge, never resolved by hand.

Usage:
  python -I scripts/generated_files.py list
  python -I scripts/generated_files.py check [--root DIR] [--all]

list   names every generated file kind with the command that regenerates it.
check  compares committed generated files with their regeneration and prints GENERATED-DRIFT <path> for each
       difference. Default: the UX inventory Markdown must equal the rendering of the committed inventory JSON
       (Qt-free; the JSON itself is checked against the live studio by ctest ux.inventory_drift). --all also runs the
       ledger-derived checks (feature evidence, owner review) in the repository. --root points the UX check at a copy
       laid out like the repository (docs/lab/engineering/rounds/round3/ux/).
Exit codes: 0 no drift, 1 drift, 2 usage error or missing file. Offline; never writes anything.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UX_REL = Path("docs/lab/engineering/rounds/round3/ux")

KINDS = [
    ("ux-inventory-md", str(UX_REL / "inventory.md").replace("\\", "/"),
     "python -I scripts/ux_inventory.py generate --tool <build>/tests/Release/mg_studio_tests.exe --program ux_inventory"),
    ("ux-inventory-json", str(UX_REL / "inventory.json").replace("\\", "/"),
     "python -I scripts/ux_inventory.py generate --tool <build>/tests/Release/mg_studio_tests.exe --program ux_inventory"
     " (drift: ctest -R ux.inventory_drift)"),
    ("feature-evidence", "docs/lab/engineering/reports/feature-evidence.md", "python -I scripts/feature_evidence.py"),
    ("owner-review", "docs/lab/engineering/rounds/round2/owner-review.md", "python -I scripts/ledger.py owner-review --write"),
    ("golden-fixtures", "tests/fixtures/**",
     "re-pin with the owning suite's update step after the merge (merge golden-touching branches last:"
     " python -I scripts/premerge_check.py order ...); never resolve by hand"),
]


def render_ux(root: Path) -> list[str]:
    sys.path.insert(0, str(ROOT / "scripts"))
    import ux_inventory  # noqa: E402  (python -I does not add the script directory)
    ux = root / UX_REL
    md, js = ux / "inventory.md", ux / "inventory.json"
    if not md.is_file() or not js.is_file():
        raise FileNotFoundError(f"missing {md if not md.is_file() else js}")
    inv = json.loads(js.read_text(encoding="utf-8"))
    want = ux_inventory.render_md(inv)
    have = md.read_text(encoding="utf-8")
    return [] if have.replace("\r\n", "\n") == want.replace("\r\n", "\n") else [f"{UX_REL.as_posix()}/inventory.md"]


def ledger_derived() -> list[str]:
    drift = []
    for path, cmd in (("docs/lab/engineering/reports/feature-evidence.md", ["scripts/feature_evidence.py", "--check"]),
                      ("docs/lab/engineering/rounds/round2/owner-review.md", ["scripts/ledger.py", "owner-review", "--check"])):
        r = subprocess.run([sys.executable, "-I", *cmd], cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0:
            drift.append(path)
    return drift


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("command", choices=("list", "check"))
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--all", action="store_true")
    try:
        a = ap.parse_args(argv)
    except SystemExit as e:
        return 2 if e.code else 0
    if a.command == "list":
        for kind, path, cmd in KINDS:
            print(f"{kind}\t{path}\t{cmd}")
        return 0
    try:
        drift = render_ux(Path(a.root))
    except (OSError, ValueError) as e:
        print(f"generated_files: ERROR {e}", file=sys.stderr)
        return 2
    if a.all:
        drift += ledger_derived()
    for p in drift:
        print(f"GENERATED-DRIFT {p} (differs from its regeneration; regenerate it, never resolve by hand)")
    print(f"generated_files check: {'FAIL' if drift else 'OK'}")
    return 1 if drift else 0


if __name__ == "__main__":
    sys.exit(main())
