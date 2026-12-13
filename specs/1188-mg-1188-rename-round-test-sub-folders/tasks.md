# Tasks: Rename round test sub-folders (MG-1188)

**Input**: specs/1188-mg-1188-rename-round-test-sub-folders/ (spec.md, plan.md, research.md R1 folder table, data-model.md, contracts/folder-map.md, quickstart.md)

**Tests**: requested (US1-US3 Independent Tests): `ctest -N` before/after, the suites registered from the moved folders, `governance.no_round_wording`, `mg_ledger validate` and `registration-unchanged`.

**Start condition**: MG-1184, MG-1185 and MG-1186 merged (word lists, check and ratchet, path map file). Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit records (`.autonomy/`, docs/lab outside docs/lab/engineering living files, gated specs/ folders), registration paths or `tests/fixtures/*` (MG-1187).

## Phase 1: Setup

- [X] T001 Configure the Release build; save `ctest --preset windows-msvc-release -N` and `mg_repo_check round-wording --summary` under specs/1188-mg-1188-rename-round-test-sub-folders/evidence/ (before)
- [X] T002 List the files to move (`git ls-files` of the five folders, including files added since `55de8ff06`) and the pin check (`mg_ledger registration-paths`, fixed-string search of tracked `*frozen.json` and hash lists for the five prefixes) in evidence/preflight.md; any pinned file stays with an allow-list row and a README pointer (Clarifications)
- [X] T003 List live readers and records with `git grep -l -F` for the five prefixes (rule of FR-002) into evidence/readers.md

## Phase 2: User Story 1 - Purpose names for the five sub-folders (P1)

**Goal**: five folders moved, readers repointed, test list unchanged. **Independent test**: the five old folders are gone and `ctest -N` names are identical.

- [X] T004 [US1] `git mv tests/governance/r6/gate_workflow tests/governance/gate_workflow` and remove the empty tests/governance/r6
- [X] T005 [P] [US1] `git mv tests/governance/r7 tests/governance/portability`
- [X] T006 [P] [US1] `git mv tests/governance/r8 tests/governance/repo_structure`
- [X] T007 [P] [US1] `git mv tests/ledger_cpp/r8 tests/ledger_cpp/planning`
- [X] T008 [P] [US1] Move every file of tests/journeys/r6 up into tests/journeys/ (only folder there)
- [X] T009 [US1] Repoint every live reader from evidence/readers.md (CMake includes in tests/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/ledger_cpp/CMakeLists.txt, path strings in tools/ and tests/ sources, living docs under docs/lab/engineering) by prefix replacement only; contents of moved files change only where they name a moved path or carry a round marker in a comment or internal variable (FR-001)
- [X] T010 [US1] Update expected-output fixtures that print their own path, showing each change in the diff (Edge Cases)
- [X] T011 [US1] Re-configure; save `ctest -N` (after) and compare: equal totals and identical sorted names (FR-003, SC-002); run the suites registered from the moved folders by their unchanged names

## Phase 3: User Story 2 - No top-level round test folder remains (P1)

**Goal**: the check guards round folders. **Independent test**: on a planted tree, `tests/r7/a.cmake` fails and `tests/r9x/a.cmake` passes (spec US2).

- [X] T012 [US2] Run `mg_repo_check round-wording --check --root <scratch tree> --ratchet <scratch ratchet with tests 0 0>` on a planted tree holding `tests/r7/a.cmake` (exit 1, names `tests/r7/`) and on one holding only `tests/r9x/a.cmake` (exit 0: `r9x` is not a listed word); record both in evidence/guard.md (FR-005, US2 scenarios)
- [X] T013 [US2] Record in evidence/guard.md the path rows still allowed for tests/r6, tests/r7, tests/r8 (MG-1033's), so SC-004 is checked when MG-1033 lands

## Phase 4: User Story 3 - Records still resolve (P2)

**Goal**: map rows and untouched records. **Independent test**: every moved file maps once to a tracked path; no record file in the diff.

- [X] T014 [US3] Append one row per moved file (`old_path new_path MG-1188`, sorted by old path) to docs/lab/history-words/engineering-path-map.tsv: "each old path once; no new path twice; append-only" (data-model PathMapRow)
- [X] T015 [US3] `git diff --name-only <base>` shows no record file; `mg_ledger validate` and `mg_ledger registration-unchanged --base origin/main` pass; record in evidence/records.md (FR-002, FR-006, SC-003)

## Phase 5: Polish

- [X] T016 Run `mg_repo_check round-wording --summary` (after) and `--lower-ratchet` for the `tests` row of docs/lab/history-words/engineering-ratchet.tsv (FR-007)
- [X] T017 Targeted tests through the test pool: `^(governance|docs)\.`, `^governance\.no_round_wording`, the ledger_cpp suite and the suites from the moved folders

## Dependencies

T001-T003 -> T004-T008 -> T009-T010 -> T011 -> US2 (T012-T013) and US3 (T014-T015) -> T016-T017.

## Parallel examples

- T005, T006, T007, T008 (different folders).
- T012 and T014 after T011.

## Implementation strategy

Moves and repointing in one commit (US1), map rows and records evidence in a second (US3), ratchet in a third; US2 needs no code beyond MG-1185 and is evidence only.

## Phase 6: Convergence

- [X] T018 Move the files that later merges added to the old folder to `tests/governance/repo_structure/` with `git mv`: `tests/governance/r8/extended_tier.cmake`, `serial_locks_b.cmake`, `test_audit.cmake` and `test_audit/**` (57 files, none hash-pinned or on the registration list); repoint `tests/governance/CMakeLists.txt` (lines 981 and 987), `tests/repo_check/batches/r8-mg1163.cmake:9`, `tests/governance/dispositions.json` (2 texts), `.gitattributes:200` and any path inside the moved files; append one `MG-1188` row per file to `docs/lab/history-words/engineering-path-map.tsv`; lower the `tests/governance` ratchet; `ctest -N` names stay identical per SC-001, US1/AC1, FR-001 (partial)
- [X] T019 After T018 check that `tests/governance/r8/` holds only the README and the three hash-pinned files the README names per FR-001 and Clarifications (partial)

Note on T018 and T019 (2026-12-12): 60 files moved, the 57 named above and three that came later (`input_builders.cmake`,
`mg965_wording_note.cmake`, `python_exceptions.tsv`). Old and new blob hashes are equal except for `test_audit.cmake` and
`test_audit/README.md`, which name their own path. No line number in `tests/governance/CMakeLists.txt` moved, so the rows of
`tests/test-audit.tsv` stay right. The path limit of `tests/governance` went from 59 to 2. The line limit stays at 2,381: the tree
is above it because of other merges. Tests not run: run deferred to the final test run; `ctest -N` was not compared.
