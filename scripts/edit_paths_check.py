#!/usr/bin/env python3
"""MG-336: the edit-path inventory matches the tree (standard library only, run with `python -I`).

  python -I scripts/edit_paths_check.py [--root DIR]

Reads docs/lab/engineering/rounds/round3/architecture/edit-paths.md (table: Kind | Edit path | Entry file | Entry symbol | Service operation |
Actor). Every entry file must exist and contain its entry symbol; every service operation must be one of commit,
restore, createBranch, checkpoint, create, promoteCandidate, cleanupCandidates; every change kind named by changeKindName in src/workspace/service.cpp must
appear in the Kind column. Exit 0 ("edit_paths_check: OK (<rows> paths, <kinds> change kinds)"), 1 drift (one
'ERROR ...' line each), 2 unreadable files. Offline; never modifies anything.
"""
import argparse
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
INVENTORY = Path("docs/lab/engineering/rounds/round3/architecture/edit-paths.md")
SERVICE = Path("src/workspace/service.cpp")
OPERATIONS = {"commit", "restore", "createBranch", "checkpoint", "create", "promoteCandidate", "cleanupCandidates"}  # MG-388 promoteCandidate, MG-389 cleanupCandidates
KIND_RE = re.compile(r'case\s+ChangeKind::\w+:\s*return\s+"([a-z_]+)"')


def rows(text: str):
    out = []
    for line in text.splitlines():
        line = line.strip()
        if not line.startswith("|") or line.startswith("|---"):
            continue
        cells = [c.strip() for c in line.strip("|").split("|")]
        if len(cells) != 6 or cells[0] == "Kind":
            continue
        out.append(cells)
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--root")
    a = ap.parse_args()
    root = Path(a.root).resolve() if a.root else REPO
    try:
        inventory = (root / INVENTORY).read_text(encoding="utf-8")
        service = (root / SERVICE).read_text(encoding="utf-8")
    except OSError as e:
        print(f"cannot read: {e}")
        return 2
    errs = []
    table = rows(inventory)
    if not table:
        errs.append(f"ERROR {INVENTORY.as_posix()}: no inventory rows")
    cache = {}
    for kind, name, rel, symbol, op, _actor in table:
        path = root / rel
        if not path.is_file():
            errs.append(f"ERROR row '{name}': entry file {rel} does not exist")
            continue
        text = cache.setdefault(rel, path.read_text(encoding="utf-8", errors="replace"))
        if symbol not in text:
            errs.append(f"ERROR row '{name}': symbol {symbol} not found in {rel}")
        if op not in OPERATIONS:
            errs.append(f"ERROR row '{name}': service operation {op} is not one of {sorted(OPERATIONS)}")
    kinds = sorted(set(KIND_RE.findall(service)))
    if not kinds:
        errs.append(f"ERROR {SERVICE.as_posix()}: no change kinds found (changeKindName)")
    listed = {r[0] for r in table}
    for k in kinds:
        if k not in listed:
            errs.append(f"ERROR change kind {k} has no edit path in {INVENTORY.as_posix()}")
    for e in errs:
        print(e)
    if errs:
        return 1
    print(f"edit_paths_check: OK ({len(table)} paths, {len(kinds)} change kinds)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
