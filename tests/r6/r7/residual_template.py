"""Residual Python template for an entry test conversion (MG-975 kit; copy to tests/r6/eNN/residual_eNN.py).

Equivalence-checklist 6.4 (3): an assertion that rests on a module attribute override or an internal function call of
the entry's analysis.py (docs/lab/round7/residual-python-baseline.md lists every site) stays in this small file; every
other assertion moves to the C++ test. governance.r7_residual_python requires each baseline site of the entry to be
named here as a `# site <old line>: <name>` line, or in the conversion's assertion map
(specs/<feature>/evidence/test_eNN.assertion-map.md) as `site <old line>: <name> unneeded: <reason>`. A site in
neither fails the check. Keep the file short: setup, the residual assertions, one OK line.
  python -I tests/r6/eNN/residual_eNN.py
"""
import importlib.util
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
ENTRY = "eNN"  # replace with the entry folder name
NAME = f"r6_{ENTRY}_residual"


def load_analysis():
    spec = importlib.util.spec_from_file_location(f"{ENTRY}_analysis", ROOT / "scripts" / "experiments" / ENTRY / "analysis.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main() -> int:
    failures = []
    mod = load_analysis()
    # site <old line>: <name>   (one line per kept baseline site, then its assertion)
    _ = mod
    for f in failures:
        print("FAIL", f)
    print(f"{NAME}: FAILED {len(failures)}" if failures else f"{NAME}: OK")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
