# Tasks: Manuscript drift check (MG-824)

**Input**: spec.md, plan.md, data-model.md, contracts/drift-cli.md, research.md, quickstart.md
**Tests**: test-first; `governance.r6_drift_clean`, `governance.r6_drift_planted`, `governance.r6_drift_unmarked`
(one file, one case each).

## Phase 1: Setup

- [X] T001 Render the synthetic fixture fragments with the MG-821 renderer from tests/r6/paper/tables/fixtures/scenario.json into tests/r6/paper/drift/fixtures/tables/ (results-summary.md, one second table and numbers.md), labelled synthetic

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/r6/paper/drift/test_drift.py with the fixture builder (read-only copy of docs/lab/paper/manuscript.md in a temporary folder with a marked results section inserted after the `## 5. Results` heading: prose without numerals, both fragments, inline numbers for every numbers.md id) and the three cases (they fail before T004); register them through one foreach in tests/r6/experiments.cmake and add test_drift.py to tests/r6/end_user_paths/honesty-reasons.json (sorted; tests/r6/paper/ is already allowed by the no_python_tooling check)

## Phase 3: User Story 1 - An unchanged paste passes (P1)

**Independent test**: `governance.r6_drift_clean`

- [X] T003 [US1] clean case: the unchanged fixture gives `clean`, exit 0, coverage ratio 1.0; CRLF plus trailing spaces still `clean`; the manuscript copy's bytes unchanged after every run, in tests/r6/paper/drift/test_drift.py
- [X] T004 [US1] Add `drift_fragments`, `drift_check` and `drift_main` plus the `drift-check` dispatch and docstring usage to scripts/experiments/evidence.py (report `midigenesis.r6.drift_check.v1`; item kind `table` | `number` | `unmarked` | `unclosed`; coverage ratio "rounded to 4 decimal places, 0 when total is 0"; exits 0/2/3 only)

## Phase 4: User Story 2 - Planted edits caught at the right place (P1)

**Independent test**: `governance.r6_drift_planted`

- [X] T005 [US2] planted case (former E27): 8 edit classes and 4 benign classes, 40 seeded positions each (`random.Random(20261203 + class index)`), one edit per manuscript, in-process checker calls; every edit reported at its line with its marker (or unmarked), 0 benign alarms; the report equals tests/r6/paper/drift/report-golden.json and the run takes under 60 s
- [X] T006 [US2] Write tests/r6/paper/drift/report-golden.json from a reviewed run of T005

## Phase 5: User Story 3 - Hand-typed numbers and coverage (P2)

**Independent test**: `governance.r6_drift_unmarked`

- [X] T007 [US3] unmarked case: numerals typed outside markers in the results section are `unmarked` items with their lines and coverage below 1.0; the real manuscript (read only, no markers) gives `clean`, coverage 0 and the no-marker warning; an unknown table or number id exits 3; a missing manuscript or tables folder exits 3; bad arguments exit 2, in tests/r6/paper/drift/test_drift.py

## Phase 6: Polish

- [X] T008 Add the `drift-check` row to scripts/experiments/README.md; build and run the three tests plus `^(governance|docs)\.` through the build token (done: full Release ctest on e5a1977ea after merging main 6547fe969: 1641 of 1643 passed, every feature test and every governance and docs test among them; test_professional_mode and research.r6_e15 failed outside this group and are rerun alone)
- [ ] T009 Real-manuscript run with markers (after MG-826 renders the tables of record and the research lead adds markers): `evidence.py drift-check` on docs/lab/paper/manuscript.md, report to .autonomy/evidence/MG-824/drift-report.json (open until then)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T004 -> T007; T006, T007 -> T008 -> T009 (T009 waits on MG-826 and the research lead's markers).

## Parallel

The cases share one file; T008's README edit is independent of the test file.

## Strategy

MVP is US1 (the checker on a clean paste). US2 is the acceptance study; US3 covers coverage and error paths.
