# E32 (MG-792, R6-105): pre-build divergence note

`research.r6_e32` drives `scripts/experiments/e32/analysis.py` on a simulated studio CLI only. The run of record has
not happened and waits for:

- MG-768 (`studio auto album`) and MG-769 (evidence build freeze);
- the studio route items the analysis checks before any call (missing on main 2026-12-06; see
  specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/plan.md, Studio route):
  `lab plant` with the copy types `exact` and `section_transplant` (and the transform enum in its catalog),
  `album add-track --song` (a planted composition as an album track), `auto album --guard off|on`;
- the frozen fixtures `tests/fixtures/r6/album-reuse/pairs.json` (intended-reuse and unrelated pairs per fold) and
  `tests/fixtures/r6/album-briefs/*.json` (E31 arm-A album briefs).

Until then a run ends `not_run: route_missing: ...` with every missing item named (spec FR-002), never a partial result.
