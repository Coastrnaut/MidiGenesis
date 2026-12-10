# Tasks: Invariant-only tests for the 18 entries (MG-1016, F31-B)

**Input**: Design documents from `specs/1016-mg-1016-invariant-only-tests-18-entries/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/invariant-map.md, quickstart.md

**Tests**: this feature is tests; every story's deliverable is a CTest. Expected values are hand-written (FR-005..007).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create `tests/evidence/entries/minv/CMakeLists.txt` (empty registration shell guarded by `if(TARGET mg_evidence AND TARGET r7_entry_cases)`) and append `include("${CMAKE_CURRENT_LIST_DIR}/minv/CMakeLists.txt")  # Round 8 MG-1016 (F31-B)` to `tests/evidence/entries/CMakeLists.txt`

## Phase 2: Foundational

- [X] T002 Confirm the include order: `tests/r6/r7/entry_cases.cmake` (target `r7_entry_cases`) is included through `tests/governance/CMakeLists.txt` (tests/CMakeLists.txt line 41) before `tests/evidence/CMakeLists.txt` (line 72); keep the `if(TARGET r7_entry_cases)` guard so builds without it skip the minv registrations (no edit to tests/r6/**)

## Phase 3: User Story 2 - step loops keep the failed iteration (P1, AC02)

**Independent test**: `ctest -R "^evidence\.r8_inv_step_loops"`.

- [X] T003 [US2] Write `tests/evidence/entries/minv/inv_step_loops.cpp` (program `r8_inv_step_loops`, `MG_TEST_MAIN_ARGS`, `r7e::parseArgs`, `mgh::Report`): verify E17 fixtures; INV-SL1 crash-seed listing keeps a `timeout` attempt and `n_units` 24; INV-SL2 crash-song `excluded_technical` names main-12 and `n_units` 23; INV-SL3 void-crash-song `raw.json` keeps main-12 as `technical_failure`; `--mutate drop-timeout` removes the timeout row from the built run's call listing before analysis
- [X] T004 [US2] Register `evidence.r8_inv_step_loops` and `evidence.r8_inv_step_loops_mutant` (`WILL_FAIL`) in `tests/evidence/entries/minv/CMakeLists.txt` through `mg_r7_converted_test(... RUNNER mg_core_tests ALLOW_INCLUDES tests/r6/r7/entry_cases.h ALLOW_LINKS r7_entry_cases FIXTURES tests/r6/e17/recorded OLD_HARNESS none)`, LABELS evidence, TIMEOUT 900, PASS `r8_inv_step_loops: OK`, FAIL `FAIL [A-Za-z0-9_.-]+:`

## Phase 4: User Story 3 - E42 pair inputs refused by name (P2, AC04)

**Independent test**: `ctest -R "^evidence\.r8_inv_pair_fields"`.

- [X] T005 [P] [US3] Write `tests/evidence/entries/minv/inv_pair_fields.cpp` (program `r8_inv_pair_fields`): INV-PF1 changed-set is `not_estimable`, reason contains `main-07.json`, call listing empty; INV-PF2 a perfect run with one paraphrase removed from brief main-01 in the run's step record is exit 5 `entry.validation.steps` and the message names main-01; INV-PF3 parse-failure-and-crash keeps pair main-03-p01 with `parse_failure` `paraphrase` and `agree` false; `--mutate keep-set` analyses `perfect` in place of `changed-set`
- [X] T006 [US3] Register `evidence.r8_inv_pair_fields` and `evidence.r8_inv_pair_fields_mutant` (`WILL_FAIL`) in `tests/evidence/entries/minv/CMakeLists.txt` (FIXTURES tests/r6/e42/recorded)

## Phase 5: User Story 4 - E31 B = C by construction (P2, AC05)

**Independent test**: `ctest -R "^evidence\.r8_inv_by_construction"`.

- [X] T007 [P] [US4] Write `tests/evidence/entries/minv/inv_by_construction.cpp` (program `r8_inv_by_construction`): build E31 `support`, set each arm-C `album links` reply to the arm-B reply of the same album and seed; INV-BC1 B-C row estimate 0, n_units 15, `b_c_by_construction` true, outcome support; INV-BC2 a second analysis of the same run gives a byte-identical record; `--mutate c-differs` skips the reply replacement
- [X] T008 [US4] Register `evidence.r8_inv_by_construction` and `evidence.r8_inv_by_construction_mutant` (`WILL_FAIL`) in `tests/evidence/entries/minv/CMakeLists.txt` (FIXTURES tests/r6/e31/recorded)

## Phase 6: User Story 1 - the retained-invariant map (P1)

**Independent test**: `ctest -R "^evidence\.r8_invariant_map"`.

- [X] T009 [US1] Write `tests/evidence/entries/minv/invariants.tsv`, header `entry invariant kind test assertion successor notes` (tab-separated): kind one of `native-new`, `retained`, `harness`, `pending`; test `-` only for `pending`; no tab, `;`, `[` or `]` in a field; rows for the 18 invariant-tests entries plus E29 and E31 per research R5 (each entry a `harness` row naming `research.r6_eNN`; E06 assertion E06-22, E29 assertion E29-21; native-new rows for E17, E42, E31; retained rows only with tests present in the configured list; partial coverage says `partial`; pending rows for E08 recovery (MG-1085), E41 relations (F13), E51/E52 oracle boundary (F34 MG-1049/MG-1050))
- [X] T010 [US1] Write `tests/evidence/entries/minv/invariant_map.cmake` per contracts/invariant-map.md (FR-003 and FR-012, including "harness rows name research.r6_*"): reads the map and the MG-1015 crosswalk, gets registered test names from `-DTESTS_FILE` or `ctest --show-only=json-v1 --test-dir <BUILD_DIR>`, and fails with `invariant_map: FAIL <entry> <field>: <detail>` on each FR-003 problem and the FR-012 rule; prints counts per kind and the not-yet-retirable list; `r8_invariant_map: OK ...` only when clean
- [X] T011 [US1] Write `tests/evidence/entries/minv/invariant_map_selftest.cmake`: planted maps and test lists under `-DWORK` for each failure (uncovered entry, unknown entry, unknown kind, non-pending without test, pending with test, unregistered test, native-new not ours, retained naming research.r6_*), each must FAIL naming the entry; the committed map with a planted full test list must pass; prints `r8_invariant_map_selftest: OK`
- [X] T012 [US1] Register `evidence.r8_invariant_map` (`-DBUILD_DIR=${CMAKE_BINARY_DIR} -DCTEST=${CMAKE_CTEST_COMMAND}`) and `evidence.r8_invariant_map_selftest` in `tests/evidence/entries/minv/CMakeLists.txt`, LABELS evidence, TIMEOUT 300

## Phase 7: Polish & verification

- [X] T013 Reconfigure and build through the build token (`cmake --preset windows-msvc-ninja`, `cmake --build --preset agent-ninja-release -j 8` below-normal); fix compile errors
- [X] T014 Run through the test token `ctest --preset agent-ninja-release -R "^evidence\.r8_(inv|invariant)" -j 4 --timeout 900`, plus `^(governance|docs)\.` and `governance.r7_test_oracle_allowlist`; save logs as `specs/1016-mg-1016-invariant-only-tests-18-entries/evidence/*.txt` (mutant logs show each check failing, FR-009/SC-004)
- [X] T015 Scope check (FR-010/SC-005): `git diff --stat c4b46f8aa -- tools/evidence/entries scripts/experiments tests/r6 tests/evidence/entries/crosswalk .autonomy/ledger.json` empty; saved as `evidence/scope.txt`

## Dependencies & Execution Order

- T001 → T002 → story phases. US2, US3, US4 (T003-T008) are independent of each other ([P] on separate source files; the CMakeLists edits are sequential).
- US1 (T009-T012) needs the native-new test names of US2-US4 registered so the map check finds them; it is ordered last although it is P1.
- T013-T015 after all stories.

## Parallel Example

```text
T005 inv_pair_fields.cpp  ||  T007 inv_by_construction.cpp   (after T003)
```

## Implementation Strategy

MVP: T001-T004 (AC02 step loops). Then US3, US4, then the map (US1) that ties every invariant to a test, then
verification. Commit after each phase.
