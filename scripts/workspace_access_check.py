#!/usr/bin/env python3
"""MG-322: architecture check - only the workspace storage adapter touches the database.

Front ends (studio GUI, CLI, MCP, visual host) and the Qt-free core must reach the workspace only through the shared
command contract / WorkspaceService (include/midigenesis/workspace/commands.h). Any direct database access there
(QSqlDatabase, QSqlQuery, QSQLITE, the SQLite C API, or the workspace database file name) is a violation.
Allowed: the storage adapter (src/workspace_qt/, include/midigenesis/workspace_qt/) and the rebuildable library index
(src/qt/library.cpp, MG-105). Also checks that every command named in the MG-322 contract is implemented.

Usage: python -I scripts/workspace_access_check.py [--root DIR]
Exit 0 ("workspace_access_check: OK ..."), 1 violations (one 'ERROR ...' line each). Standard library only; offline.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SCANNED = ("src/gui", "src/cli", "src/mcp", "src/visualhost", "src/workspace", "src/core", "src/orchestration",
           "include/midigenesis/gui", "include/midigenesis/mcp", "include/midigenesis/workspace")
PATTERN = re.compile(r"QSqlDatabase|QSqlQuery|QSQLITE|\bsqlite3_\w+|workspace\.sqlite")
EXTENSIONS = {".cpp", ".h", ".hpp", ".cc", ".txt"}
COMMANDS = ("workspace.info", "branch.list", "branch.create", "snapshot.read", "change.stage", "change.commit",
            "revision.restore", "history.list", "checkpoint.create", "checkpoint.latest")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=str(ROOT))
    args = ap.parse_args()
    root = Path(args.root)
    errors = []
    scanned = 0
    for rel in SCANNED:
        base = root / rel
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix not in EXTENSIONS:
                continue
            scanned += 1
            text = path.read_text(encoding="utf-8", errors="replace")
            for n, line in enumerate(text.splitlines(), 1):
                m = PATTERN.search(line)
                if m:
                    errors.append(f"ERROR direct database access '{m.group(0)}' in {path.relative_to(root).as_posix()}:{n}"
                                  " (use the workspace service command contract)")
    commands = root / "src" / "workspace" / "commands.cpp"
    if commands.is_file():
        text = commands.read_text(encoding="utf-8")
        for c in COMMANDS:
            if f'"{c}"' not in text:
                errors.append(f"ERROR command '{c}' of the MG-322 contract is not implemented in src/workspace/commands.cpp")
    else:
        errors.append("ERROR src/workspace/commands.cpp missing (shared command contract)")
    for e in errors:
        print(e)
    if errors:
        return 1
    print(f"workspace_access_check: OK ({scanned} files scanned, {len(COMMANDS)} commands)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
