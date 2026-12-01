# MG-540 Manual accessibility review - evidence

Worktree agent run, 2026-12-01, on the branch after ebbb83a7 (MG-539). Automated preparation only. The owner Narrator
and high-contrast walkthrough is owner-only real validation: not performed, not claimed; every script is pending.

Built:
- `docs/round3/evaluation/accessibility-review.md`: how to start (Narrator keys S411, contrast themes S783/S784,
  studio themes); Narrator scripts NR1 first song, NR2 tracks and layered roll note list, NR3 workbench proposal review,
  NR4 alerts without moving focus, NR5 keyboard reference; high-contrast scripts HC1 studio High contrast, HC2 Windows
  contrast themes while running, HC3 contrast theme with 200 % text; 21-row expected-announcement table; automated
  evidence (labelled automated); record form and naming; 7 remaining limitations (2 automated findings, 2 platform,
  3 design); forbidden claims; evidence status.
- `scripts/accessibility_review_check.py` with `--self-test` (16 planted defect classes); CTest
  `governance.accessibility_review`, `governance.accessibility_review_negative`.
- `tests/gui/test_accessibility_review.cpp` (RUN_SERIAL): every table row's role and accessible name equal the live
  accessibility tree (21 in the Studio 2.0 shell, 9 window-level rows also in the classic window).
- Links from `protocol.md` (no result change) and `records/README.md`.

Files:
- `red-phase.log`: checker exit 2 (document missing); announcement test 2 of 5 failed (0 rows).
- `test_accessibility_review.txt`: 5/5 (21 studio2 rows, 9 classic rows match).
- `ctest-release-targeted.log`: 5/5 (both governance checks, the announcement test, evaluation protocol checks).
- `ctest-governance-docs.log`: 49/49.

Not built: no Qt-free core change (no core build needed); no product behaviour change. Release build of the new test
target only (the rest of the tree was built for MG-539 on the same base).

Owner-pending: NR1..NR5, HC1..HC3 (MG-315 W7, A3, A4, A5, A6, A8).
