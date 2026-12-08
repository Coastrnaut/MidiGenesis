"""Residual Python of research.r6_e34 (MG-982; MG-975 template): the assertion that reads the E34 analysis source text
stays here until scripts/experiments/e34/analysis.py is removed (R-source, contracts/residual-dispositions.md). Every
other old assertion is in tests/r6/e34/test_e34.cpp. The source is parsed, never imported or run.
  python -I tests/r6/e34/residual_e34.py [--evidence MG_EVIDENCE]
"""
import ast
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
ENTRY = "e34"
NAME = f"r6_{ENTRY}_residual"
BANNED = {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing", "concurrent"}


def main() -> int:
    failures = []
    # site 159: analysis.py import check (old: the pre-migration analysis; new: the step list that replaced it)
    tree = ast.parse((ROOT / "scripts" / "experiments" / ENTRY / "analysis.py").read_text(encoding="utf-8"))
    names = {n.names[0].name for n in ast.walk(tree) if isinstance(n, (ast.Import, ast.ImportFrom)) and n.names} | \
            {n.module for n in ast.walk(tree) if isinstance(n, ast.ImportFrom)}
    if names & BANNED:
        failures.append(f"no network or process module imported: {sorted(n for n in names if n)}")
    for f in failures:
        print("FAIL", f)
    print(f"{NAME}: FAILED {len(failures)}" if failures else f"{NAME}: OK")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
