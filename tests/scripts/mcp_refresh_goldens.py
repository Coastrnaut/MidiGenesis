"""Regenerates the expected stdout of the MCP stdio golden sessions (tests/fixtures/mcp/interop/*.expected.jsonl).

Usage: python -I tests/scripts/mcp_refresh_goldens.py EXE VERSION [NAME ...]
Runs EXE --verbose with each NAME.in.jsonl on stdin and writes NAME.expected.jsonl with the server version replaced by
@VERSION@ (as tests/cmake/mcp_stdio_test.cmake substitutes it). Review the diff before committing: a golden is an oracle, and a
refresh must only contain intended changes. Default names: legacy_2025-11-25, modern_2026-07-28, resources_2026-07-28.
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
INTEROP = ROOT / "tests" / "fixtures" / "mcp" / "interop"


def main() -> int:
    exe, version = sys.argv[1], sys.argv[2]
    names = sys.argv[3:] or ["legacy_2025-11-25", "modern_2026-07-28", "resources_2026-07-28"]
    for name in names:
        data = (INTEROP / f"{name}.in.jsonl").read_bytes()
        out = subprocess.run([exe, "--verbose"], input=data, capture_output=True, timeout=60, check=True).stdout
        text = out.decode("utf-8").replace("\r\n", "\n").replace(f'"version":"{version}"', '"version":"@VERSION@"')
        (INTEROP / f"{name}.expected.jsonl").write_bytes(text.encode("utf-8"))
        print(name, len(text.splitlines()), "lines")
    return 0


if __name__ == "__main__":
    sys.exit(main())
