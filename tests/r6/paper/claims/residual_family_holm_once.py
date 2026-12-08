"""MG-973 residual of governance.r6_family_holm_once: Holm runs once per family and once at round level.

  python -I residual_family_holm_once.py <planted root>

The one in-process assertion of the old test_family_holm_once.py that a subprocess cannot observe: count the
stats.holm calls of evidence.family_table on the planted root (copied verbatim). Since MG-964 the
family_table counted is the pre-MG-964 evidence.py's (tests/r6/runner/oracle_evidence.py); the C++ count is
family_holm_once.cpp's. Prints `residual_family_holm_once: OK`
last, only when the count held."""
import sys
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parents[4] / "scripts" / "experiments"
sys.path.insert(0, str(SCRIPTS))


def main():
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else None
    if root is None or not root.is_dir():
        print("FAIL residual: usage residual_family_holm_once.py <planted root>")
        return 2
    sys.path.insert(0, str(SCRIPTS.parents[1] / "tests" / "r6" / "runner"))
    import oracle_evidence  # noqa: E402  (MG-964: family_table left evidence.py; the pre-MG-964 file is the oracle)
    evidence = oracle_evidence.load()
    if not hasattr(evidence, "family_table"):
        print("FAIL residual: evidence.family_table not found")
        return 1
    calls = []
    real = evidence.stats.holm
    evidence.stats.holm = lambda cells, alpha=0.05: calls.append(len(cells)) or real(cells, alpha)
    try:
        evidence.family_table(root)
    finally:
        evidence.stats.holm = real
    if sorted(calls) != [3, 3, 6]:
        print(f"FAIL stats.holm calls {calls} (one per family, one round level)")
        return 1
    print("residual_family_holm_once: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
