# Tasks: Rename the top-level round test files (MG-1186)

**Input**: specs/1186-mg-1186-rename-top-level-round-test-files/ (spec.md, plan.md, research.md R1 name table, data-model.md, contracts/path-map.md, quickstart.md)

**Tests**: requested (US1/US2 Independent Tests): `ctest -N` before/after comparison, `governance.no_round_wording`, `mg_ledger validate` and `registration-unchanged`.

**Start condition**: MG-1184 and MG-1185 merged (inventory, check, ratchet). Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit records: `.autonomy/ledger.json`, gate manifests, gated specs/ folders, docs/lab outside docs/lab/engineering, the 23 registration paths.

## Phase 1: Setup

- [X] T001 Configure the Release build and save `ctest --preset windows-msvc-release -N` to specs/1186-mg-1186-rename-top-level-round-test-files/evidence/ctest-before.txt; save `mg_repo_check round-wording --summary` to evidence/summary-before.txt
- [X] T002 Run `mg_ledger registration-paths` and the allow-list check: none of the 22 old paths may be listed or hash-pinned; record the result in evidence/preflight.md (Edge Cases)

## Phase 2: Foundational

- [X] T003 Create docs/lab/history-words/engineering-path-map.tsv with the header `old_path\tnew_path\tfeature` if it does not exist yet (contract path-map.md)

## Phase 3: User Story 1 - Purpose names for the 22 files (P1)

**Goal**: 22 files renamed and every live reader repointed. **Independent test**: no top-level `tests/*.cmake` name carries a round marker; `ctest -N` names identical.

- [X] T004 [US1] `git mv` each of the 22 files to its research R1 name (for example tests/round5_judge.cmake -> tests/pairwise_judge.cmake, tests/r6_screen.cmake -> tests/originality_screen.cmake)
- [X] T005 [US1] Repoint the 21 include lines in tests/CMakeLists.txt (lines 162-225) and the include in tests/governance/CMakeLists.txt:417 to the new names, rewording their round-marker comments
- [X] T006 [P] [US1] Repoint the comments naming the old files in tests/repo_check/batches/r6-273.cmake:2 and tests/repo_check/batches/r6-282.cmake:3
- [X] T007 [US1] Reword round markers in the comments and internal variable names of the 22 renamed files only; test names, labels, commands, properties and conditions stay byte-identical (FR-001) — verify with `git diff -M --word-diff` that only comment or variable tokens changed
- [X] T008 [US1] Re-configure, save `ctest -N` to evidence/ctest-after.txt and compare: equal totals and identical sorted name lists (FR-003, SC-002)

## Phase 4: User Story 2 - Old paths still resolve for records (P1)

**Goal**: map rows and untouched records. **Independent test**: each old path appears once in the map with a tracked new path.

- [X] T009 [US2] Append the 22 rows (`old_path new_path MG-1186`) to docs/lab/history-words/engineering-path-map.tsv in the research R1 order: "each old path appears once; no new path appears twice" (data-model PathMapRow)
- [X] T010 [US2] Run `mg_ledger validate` and `mg_ledger registration-unchanged --base origin/main`; record both results in evidence/records.md (FR-005, SC-004)

## Phase 5: Polish

- [X] T011 Run `mg_repo_check round-wording --summary` (evidence/summary-after.txt), then `--lower-ratchet` to lower the `tests` row of docs/lab/history-words/engineering-ratchet.tsv (FR-006)
- [X] T012 Report the two comment-only files (tests/ux_design_checks.cmake, tests/reconciliation_notes.cmake) as an MG-1033 follow-up in evidence/preflight.md (Edge Cases)
- [X] T013 Targeted tests through the test pool: `^governance\.no_round_wording`, `^(governance|docs)\.` and the suites registered from the 22 renamed files (by their unchanged test names)

## Dependencies

T001-T002 -> T003 -> T004 -> T005-T007 -> T008 -> T009-T010 -> T011-T013. T006 runs beside T005 (different files).

## Parallel examples

- T005 (tests/CMakeLists.txt, tests/governance/CMakeLists.txt) and T006 (tests/repo_check/batches/*).

## Implementation strategy

One commit for the moves and repointing (US1), one for the map rows (US2), one for the ratchet; the test list is compared before any commit is pushed.
