"""Forwards to the one golden front end (MG-651): python -I scripts/update_goldens.py --class mcp --reason TEXT [...].

Kept so old instructions keep working: the MCP stdio goldens (tests/fixtures/mcp/interop/*.expected.jsonl and the shared
tool catalogue tools.catalog.txt) are now written only by scripts/update_goldens.py, which requires --reason, refuses a
dirty tree or a stale build and writes a diff report. Usage: python -I tests/scripts/mcp_refresh_goldens.py --reason TEXT
[other update_goldens.py options]. The old positional form (EXE VERSION [NAME ...]) is refused.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main() -> int:
    args = sys.argv[1:]
    if args and not args[0].startswith("-"):
        print("mcp_refresh_goldens: the positional form is retired; use "
              "python -I scripts/update_goldens.py --class mcp --reason TEXT")
        return 2
    return subprocess.call([sys.executable, "-I", str(ROOT / "scripts" / "update_goldens.py"), "--class", "mcp", *args])


if __name__ == "__main__":
    sys.exit(main())
