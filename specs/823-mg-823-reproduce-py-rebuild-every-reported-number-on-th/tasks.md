# Tasks: reproduce: rebuild every reported number on the evidence build (MG-823)

**Input**: spec.md, plan.md, data-model.md, contracts/reproduce-cli.md, research.md, quickstart.md
**Tests**: test-first; `governance.r6_reproduce_rebuilds`, `governance.r6_reproduce_planted_difference`,
`governance.r6_reproduce_timing_tolerated`, `governance.r6_reproduce_wrong_build` (one file, one case each).

## Phase 1: Setup

- [X] T001 Write tests/r6/pipeline/reproduce/test_reproduce.py with the planted helper: an MG-786 pipeline root (E81, E82, the slot binaries under bin/release recorded as the planted evidence build), one clean run-all whose result.json and manifest.json are copied into the root's results folder, a planted inventory and table spec, `claims holm`, `claims table` and `tables` rendered into the root's evidence-release folder, then a git commit of the root

## Phase 2: Foundational (tests first)

- [X] T002 Write the four cases in tests/r6/pipeline/reproduce/test_reproduce.py (they fail before T004) and register them with the slot binaries through one foreach in tests/r6/experiments.cmake; add test_reproduce.py to tests/r6/end_user_paths/honesty-reasons.json (tests/r6/pipeline/ is already allowed by the no_python_tooling check)

## Phase 3: User Story 1 - Rebuild and agree (P1)

**Independent test**: `governance.r6_reproduce_rebuilds`

- [X] T003 [US1] rebuilds case: outcome `reproduced`, exit 0, compared entries 2 and every committed rendered file counted, the class lists printed, committed files unchanged (hashes), the re-run ran every entry (none reused), and a root without a committed claim table lists it as `not_committed` and still reproduces, in tests/r6/pipeline/reproduce/test_reproduce.py
- [X] T004 [US1] Add `reproduce_main` and its helpers (build check through `RX.check_evidence_build` over every configuration, run-all `--rerun-all --bin-root` child into `<run>/pipeline`, shadow-root re-render, `compare_json`, `compare_text`, report `midigenesis.r6.reproduce.v1` on stdout and in `reproduce-report.json`, exits 0/5/5/2/3) plus the `reproduce` dispatch in scripts/experiments/evidence.py

## Phase 4: User Story 2 - A difference fails (P1)

**Independent test**: `governance.r6_reproduce_planted_difference`

- [X] T005 [US2] planted_difference case: one digit of a reported number in a committed result.json changed (and committed) gives `differs`, exit 5, first difference naming `E-81/result.json`, the field path and both values; a planted change in a committed tables line gives `differs` naming the file and line; a committed result folder removed (the re-run now produces a result never committed) gives `differs` in tests/r6/pipeline/reproduce/test_reproduce.py

## Phase 5: User Story 3 - Timing tolerated (P1)

**Independent test**: `governance.r6_reproduce_timing_tolerated`

- [X] T006 [US3] timing_tolerated case: a committed manifest change in a timing field only gives `reproduced`, exit 0, with that field listed under timing with both values; a volatile change (host or absolute path) is ignored and counted in tests/r6/pipeline/reproduce/test_reproduce.py

## Phase 6: User Story 4 - Wrong build (P1)

**Independent test**: `governance.r6_reproduce_wrong_build`

- [X] T007 [US4] wrong_build case: a record naming another source commit gives `wrong_build`, exit 5, the differing field named, and no run-all child ran (no pipeline folder); no record exits 3; missing --build-dir exits 2 in tests/r6/pipeline/reproduce/test_reproduce.py

## Phase 7: Polish

- [X] T008 Add the `reproduce` row to scripts/experiments/README.md and the usage line to the evidence.py docstring; build and run the four tests plus `^(governance|docs)\.` through the build token (done: full Release ctest on e5a1977ea after merging main 6547fe969: 1641 of 1643 passed, every feature test and every governance and docs test among them; test_professional_mode and research.r6_e15 failed outside this group and are rerun alone)
- [ ] T009 Run of record (MG-826, after MG-769 and every entry result): `evidence.py reproduce --build-dir <evidence build>` on the repository; report to .autonomy/evidence/MG-823/reproduce-report.json (open until then)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005, T006, T007 -> T008 -> T009 (T009 waits on MG-769 and MG-826).

## Parallel

The cases share one file; T008's README edit is independent of the test file.

## Strategy

MVP is US1 plus US4 (the build check). US2 and US3 exercise the tolerance classes on the same planted root.
