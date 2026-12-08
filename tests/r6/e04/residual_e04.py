"""Residual Python of research.r6_e04 (MG-980; MG-975 template): the old check that compared the analysis' mid-rank
AUC with the retained independent oracle stays here (R-oracle, contracts/residual-dispositions.md). The AUC rows the C++
analysis wrote for the recorded found-noisy case (motif detector, both views) are compared with
scripts/experiments/stats.py auc_mann_whitney (a tie counts 0.5) on the scores the same run wrote to cases.json; the
missed plantings and the unflagged negatives tie at 0, so the tie rule is exercised. Every other old assertion of
tests/r6/e04/test_e04.py is in tests/r6/e04/test_e04.cpp. Constants come only from `mg_evidence entry describe`, the
statistic only from stats.py. Reads the two files test_e04.cpp names; runs no studio and opens no socket.
  python -I tests/r6/e04/residual_e04.py --evidence MG_EVIDENCE --cases RUN/cases.json --auc AUC.json
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "scripts" / "experiments"))
import stats  # noqa: E402  (the retained independent oracle)

NAME = "residual_e04"


def describe(evidence):
    r = subprocess.run([evidence, "entry", "describe", "--entry", "E04", "--json"], capture_output=True, text=True,
                       timeout=120)
    return json.loads(r.stdout)["result"] if r.returncode == 0 and r.stdout.strip() else {}


def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("--evidence", required=True)
    p.add_argument("--cases", required=True)
    p.add_argument("--auc", required=True)
    a = p.parse_args()
    failures, checks = [], [0]

    def expect(ok, msg):
        checks[0] += 1
        if not ok:
            failures.append(msg)

    d = describe(a.evidence)
    expect("auc_mann_whitney" in d.get("methods", []) and d.get("constants", {}).get("DETECTORS", {}).get("value", [""])[0]
           == "motif", f"describe: E04 declares auc_mann_whitney and motif is its first detector: {d.get('methods')}")
    cases = json.loads(Path(a.cases).read_text(encoding="utf-8"))
    rows = json.loads(Path(a.auc).read_text(encoding="utf-8"))
    # site 184: auc_row (old line 212: mod.auc_row; old line 214: stats.auc_mann_whitney, "with ties")
    pos = [c["motif"]["score"] for c in cases["cases"] if c.get("motif") is not None]
    neg_all = [g["motif"]["score"] for g in cases["negatives"] if g.get("motif") is not None]
    neg_unrel = [g["motif"]["score"] for g in cases["negatives"] if g.get("motif") is not None and not g["related"]]
    expect(len(pos) > 0 and len(neg_unrel) > 0 and set(pos) & set(neg_unrel),
           f"the found-noisy scores hold ties between positives and negatives: {len(pos)} positives, "
           f"{len(neg_unrel)} unrelated negatives")
    for view, neg in (("primary_view", neg_unrel), ("sensitivity_view", neg_all)):
        want = stats.auc_mann_whitney(pos, neg)
        got = rows.get(view, {}).get("estimate")
        expect(isinstance(got, (int, float)) and abs(got - want) < 1e-12,
               f"mid-rank AUC ({view}) equals stats.auc_mann_whitney with ties: {got} vs {want}")
    for f in failures:
        print(f"FAIL {NAME}: {f}")
    print(f"{NAME}: FAILED {len(failures)}" if failures else f"{NAME}: OK checks={checks[0]}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
