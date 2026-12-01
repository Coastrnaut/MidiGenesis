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
SCANNED = ("src/gui", "src/cli", "src/cli_ws", "src/mcp", "src/visualhost", "src/workspace", "src/core", "src/orchestration",
           "include/midigenesis/gui", "include/midigenesis/mcp", "include/midigenesis/workspace")
PATTERN = re.compile(r"QSqlDatabase|QSqlQuery|QSQLITE|\bsqlite3_\w+|workspace\.sqlite")
EXTENSIONS = {".cpp", ".h", ".hpp", ".cc", ".txt"}
COMMANDS = ("workspace.info", "branch.list", "branch.create", "snapshot.read", "change.stage", "change.commit",
            "revision.restore", "history.list", "checkpoint.create", "checkpoint.latest")


SQL_CALL = re.compile(r"\b(runSql|runPlain|prepare|exec)\(")
# A value spliced into the SQL text: concatenation, QString::arg or number formatting inside the call's first argument.
SPLICE = re.compile(r"\+|\.arg\(|QString::number|std::to_string")


def _call_args(text: str, start: int, index: int = 0) -> str:
    """Text of argument `index` of a call whose '(' ends at `start` (balanced parentheses, quotes skipped)."""
    depth, i, out, arg = 1, start, [], 0
    in_str = False
    while i < len(text) and depth:
        c = text[i]
        if in_str:
            if c == "\\":
                out.append(text[i:i + 2])
                i += 2
                continue
            if c == '"':
                in_str = False
            out.append(c)
        elif c == '"':
            in_str = True
            out.append(c)
        elif c == "(":
            depth += 1
            out.append(c)
        elif c == ")":
            depth -= 1
            if depth:
                out.append(c)
        elif c == "," and depth == 1:
            if arg == index:
                break
            arg += 1
            out = []
        else:
            out.append(c)
        i += 1
    # Only the SQL argument matters; drop string literal contents so SQL text like 'a + b' is not flagged.
    return re.sub(r'"(?:[^"\\]|\\.)*"', '""', "".join(out))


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
    # MG-323: in the storage adapter, SQL is only run through runSql()/runPlain()/prepare()/exec() with constant text;
    # building the SQL argument with +, .arg() or QString::number would splice values into SQL.
    adapter = root / "src" / "workspace_qt"
    if adapter.is_dir():
        for path in sorted(adapter.glob("*.cpp")):
            scanned += 1
            text = path.read_text(encoding="utf-8", errors="replace")
            for m in SQL_CALL.finditer(text):
                args = _call_args(text, m.end(), 1 if m.group(1) in ("runSql", "runPlain") else 0)
                if SPLICE.search(args):
                    line = text.count("\n", 0, m.start()) + 1
                    errors.append(f"ERROR SQL text built from values in {path.relative_to(root).as_posix()}:{line}"
                                  " (bind values as parameters)")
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
