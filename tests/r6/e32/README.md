# E32 (MG-792, R6-105): pre-build divergence note

What this is: a note on experiment E32 before its run of record.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the E32 research test runs on a
simulated studio command line only.

`research.r6_e32` drives `scripts/experiments/e32/analysis.py` on a simulated studio CLI only. The run of record has
not happened and waits for:

- MG-768 (`studio auto album`) and MG-769 (evidence build freeze);
- the studio route items the analysis checks before any call (missing on main 2026-12-06; see
  specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/plan.md, Studio route):
  `lab plant` with the copy types `exact` and `section_transplant` (and the transform enum in its catalog),
  `album add-track --song` (a planted composition as an album track), `auto album --guard off|on`;
  chore C57 (2026-12-08) adds these three routes: `lab plant` lists `transform` as an enum and plants `exact` and
  `section_transplant` (src/analysis/transform_suite_copies.cpp), `album add-track --song FILE` takes the .mgproj that
  `lab plant --out` writes (an MGL `--song` is compiled at the lab default seed 20261203), and `auto album --guard
  off|on` switches the MG-746 guard in the album loop (absent = on, as before);
- the frozen fixtures `tests/fixtures/r6/album-reuse/pairs.json` (intended-reuse and unrelated pairs per fold) and
  `tests/fixtures/r6/album-briefs/*.json` (E31 arm-A album briefs).

Until then a run ends `not_run: route_missing: ...` with every missing item named (spec FR-002), never a partial result.
