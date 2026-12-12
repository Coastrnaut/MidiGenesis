# Paper v1 statistics comparison (MG-1082 US4, R8F35-AC03)

Date: 2026-12-10. Branch round8/mg-1081-1085-realrun at 7d8be08b0. One-off finding report, run once by
hand; not a CTest and not a build step. Old side: `docs/lab/paper/exp/stats.py` imported read-only with `python -I`
(sha256 of its LF bytes `1b924fc97b0ed661fa45735186d7a7e13becb7b5b8717274e85e4e3ddf71d095`); native side: `studio stats`
of this branch's Release build (`midigenesis_studio_core studio stats <verb> --params ... --json`). The driver lived in
the agent's scratch folder (not committed); its inputs and outputs are below in full.

## Status of the 9 functions

| function | active | native counterpart |
|---|---|---|
| wilson | no | `studio stats proportion` (single form, `wilson`) |
| _ranks | no (helper) | inside `association` and `paired` |
| wilcoxon_signed_rank | no | `studio stats paired` (`p_two_sided`, `test_result.w_plus`, `zeros`); rank-biserial r not reported |
| mcnemar_exact | no | `studio stats proportion` (paired form, `mcnemar.p_two_sided`) |
| holm | no | `studio stats adjust` (`correction: holm`) |
| spearman | no | `studio stats association` (`method: spearman`) |
| kendall_tau_b | no | `studio stats association` (`method: kendall`) |
| bootstrap_ci | no | `studio stats bootstrap` (`method: percentile`, same seed 20261203) |
| median | no | `studio stats bootstrap` (`statistic: median`, `row.estimate`) |

"Active" means run by a build, test, CI step or current runbook: none runs docs/lab/paper/exp (tests/cmake/x1_census.cmake
runs the C++ command; its X1 mention is a comment). Per R8F35 ("Paper v1 native stats only if active") nothing is ported.

## Comparison on hand inputs

| function | input | Paper v1 stats.py | studio stats | outcome |
|---|---|---|---|---|
| wilson | k=0 n=10 | [0.0, 0.2775327998628892] | [0.0, 0.2775327998628892] | equal |
| wilson | k=3 n=20 | [0.052368745896216595, 0.36041886474075696] | [0.052368745896216595, 0.36041886474075696] | equal |
| wilson | k=20 n=20 | [0.8388748419471806, 1.0] | [0.8388748419471806, 1.0] | equal |
| mcnemar_exact | b=0 c=6 | 0.03125 | 0.03125 | equal |
| mcnemar_exact | b=3 c=9 | 0.14599609375 | 0.14599609375 | equal |
| mcnemar_exact | b=5 c=5 | 1.0 | 1.0 | equal |
| wilcoxon_signed_rank p | [1, 2, 3, 4, 5, 6, 7, 8, 9, 10] | 0.001953125 | 0.001953125 | equal |
| wilcoxon_signed_rank W+ | [1, 2, 3, 4, 5, 6, 7, 8, 9, 10] | 55.0 | 55.0 | equal |
| wilcoxon_signed_rank zeros | [1, 2, 3, 4, 5, 6, 7, 8, 9, 10] | 0 | 0 | equal |
| wilcoxon_signed_rank rank-biserial r | [1, 2, 3, 4, 5, 6, 7, 8, 9, 10] | 1.0 | not reported by studio stats paired | DIFFERENCE |
| wilcoxon_signed_rank p | [1, 2, 3, -4, 5, 6, 7, 8] | 0.0546875 | 0.0546875 | equal |
| wilcoxon_signed_rank W+ | [1, 2, 3, -4, 5, 6, 7, 8] | 32.0 | 32.0 | equal |
| wilcoxon_signed_rank zeros | [1, 2, 3, -4, 5, 6, 7, 8] | 0 | 0 | equal |
| wilcoxon_signed_rank rank-biserial r | [1, 2, 3, -4, 5, 6, 7, 8] | 0.7777777777777778 | not reported by studio stats paired | DIFFERENCE |
| wilcoxon_signed_rank p | [0.4, -0.1, 0.7, 0.2, 0.0, 0.5, 0.2, -0.2] | 0.125 | 0.125 | equal |
| wilcoxon_signed_rank W+ | [0.4, -0.1, 0.7, 0.2, 0.0, 0.5, 0.2, -0.2] | 24.0 | 24.0 | equal |
| wilcoxon_signed_rank zeros | [0.4, -0.1, 0.7, 0.2, 0.0, 0.5, 0.2, -0.2] | 1 | 1 | equal |
| wilcoxon_signed_rank rank-biserial r | [0.4, -0.1, 0.7, 0.2, 0.0, 0.5, 0.2, -0.2] | 0.7142857142857143 | not reported by studio stats paired | DIFFERENCE |
| holm | [0.01, 0.04, 0.03] | [0.03, 0.06, 0.06] | [0.03, 0.06, 0.06] | equal |
| spearman | x=[1, 2, 3, 4, 5, 6] y=[2, 1, 4, 3, 6, 6] | 0.8696565534786727 | 0.8696565534786727 | equal |
| kendall_tau_b | x=[1, 2, 3, 4, 5, 6] y=[2, 1, 4, 3, 6, 6] | 0.6900655593423543 | 0.6900655593423543 | equal |
| bootstrap_ci | units=[0.1, 0.4, 0.35, 0.8, 0.5, 0.2, 0.9, 0.3] reps=10000 seed=20261203 | [0.275, 0.63125] | [0.275, 0.63125] | equal |
| median | [0.1, 0.4, 0.35, 0.8, 0.5, 0.2, 0.9, 0.3] | 0.375 | 0.375 | equal |
| median (planted wrong native value) | [0.1, 0.4, 0.35, 0.8, 0.5, 0.2, 0.9, 0.3] | 0.375 | 0.375001 | DIFFERENCE |

The last row plants a wrong native value (median + 1e-6) and is reported as a difference, so the comparison is not
vacuous. Tolerance: relative 1e-12 for reals; every equal row is in fact bit-equal at the printed precision.

## Findings

- F1 (difference, reporting only): `studio stats paired` does not report the matched-pairs rank-biserial correlation r
  that Paper v1's `wilcoxon_signed_rank` returns (1.0, 0.7778 and 0.7143 on the three inputs). Every other Paper v1
  statistic has a native value equal to the Paper v1 value on these inputs, including the seeded percentile bootstrap.
  Paper v1 results that cite r keep their recorded numbers (no retrospective rewrite); a native r, if research needs it
  for the new study, is an open item for research and the stats owner (Round 8 statistics features), not this feature.
- F2 (no change): Paper v1 files (docs/lab/paper/exp/*, x8-results.*) are byte-unchanged by this feature; their
  retirement is research's decision (census class historical).

The committed X8 inputs (docs/lab/paper/exp/x8-results.json) hold recorded results, not raw per-unit values, so no
recompute on them is possible here; that is a limitation, recorded and not worked around (no out/ reads).
