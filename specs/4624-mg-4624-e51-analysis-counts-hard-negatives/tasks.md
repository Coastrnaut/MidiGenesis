# Tasks: The theory-checker analysis counts planted negatives (MG-4624)

**Input**: [spec.md](spec.md), [plan.md](plan.md). Boxes are open for the independent reader; the log is that of the first
gate that holds this commit.
Ticked from the reader's report closeout/reads-g45-b.md (sha256 0c15fccb3a), which names the logs of candidate 45.

## User Story 1

- [x] T001 [US1] Version 2 counts the near misses and names itself; an unknown version is refused: `tools/evidence/entries/e51.cpp`; `versionBlock` in `tests/r6/e51/test_e51.cpp`. Test `research.r6_e51`.
- [x] T002 [US1] New runs name version 2: `scripts/experiments/e51/analysis.py`. Test `research.r6_e51_dry_run`.

## User Story 2

- [x] T003 [US2] Version 1 stays equal to the recorded analysis: `tests/r6/e51/test_e51.cpp` (E51-V01, V02), `tests/evidence/entries/m4/equiv_m4.py`. Tests `research.r6_e51`, `research.r7_equiv_e51`.
- [x] T004 [US2] The equivalence record names the new version: `docs/lab/engineering/rounds/round7/equivalence/e51.md`.

## Dependencies

None outside the order of the list.
