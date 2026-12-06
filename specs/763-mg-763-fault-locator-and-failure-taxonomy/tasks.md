# Tasks: Fault locator and failure taxonomy (MG-763)

**Input**: specs/763-mg-763-fault-locator-and-failure-taxonomy/ (spec.md, plan.md, contracts/failure-taxonomy.md, data-model.md)

**Pipelined rule**: implement starts only once MG-703 and MG-746 are on main (`git log main --grep MG-703`, `--grep MG-746`), then `git merge main`.

## Phase 1: Setup

- [x] T001 Bind the feature (`mg_ledger bind MG-763`) and create specs/763-mg-763-fault-locator-and-failure-taxonomy/
- [X] T002 Confirm MG-703 and MG-746 on main and merge main into the branch (pipelined rule)

## Phase 2: Foundational

- [X] T003 Declare the API of the contract (kTaxonomyVersion "mg-763/1", FailureCode, FaultLocation with kinds track_bars|section|song|album_track|album_seam|run, TaxonomyFault, TaxonomyLocator, classifyStep, classifyAlbum, countFaults, failureCodes, taxonomyHash) in include/midigenesis/orchestration/autonomy_faults.h
- [X] T004 Register programs and CTests `core.r6_auto_fault_locator` (TIMEOUT 600) and `core.r6_auto_failure_taxonomy` (TIMEOUT 120) with PASS_REGULAR_EXPRESSION `<name>: OK` in tests/core/CMakeLists.txt; re-run `cmake --preset windows-msvc-ninja`

## Phase 3: User Story 1 - musical faults located (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_auto_fault_locator$"` (seeded part)

- [X] T005 [US1] Write the seeded part of tests/r6/autonomy/faults/fault_locator_check.cpp: for each non-refused entry of tests/r6/faults/answer-key.json rebuild the faulted song (MG-681 fault_suite.h), evaluate it (evaluateLoopSong with the key's ceiling for recurrence), run `locateAll` and require the key's code (class -> code map of the contract) and the key's `track`, `bar`, `bar_last` and `section` exactly; unfaulted inputs give no fault of the planted class (fails before T006-T008)
- [X] T006 [US1] Implement the table, check->code mapping and ordering in src/orchestration/autonomy_faults.cpp
- [X] T007 [US1] Implement bar-level localisation (chord_fit bars, register collision 2-bar window, shortened section, tempo-drift section, recurrence copy run) in src/orchestration/autonomy_faults.cpp
- [X] T008 [US1] Make TaxonomyLocator the loop's default locator and add `code` and `where` to the locate step's fault JSON in src/orchestration/autonomy_loop.cpp (MG-758/761/762/764 tests stay green)

## Phase 4: User Story 2 - process failures coded and counted (P1)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_auto_fault_locator$"` (process part)

- [X] T009 [P] [US2] Add nine mock scripts (mg.auto.mock_script/1), one per process fault, and an unknown-failure probe under tests/r6/autonomy/faults/process-scripts/
- [X] T010 [US2] Extend fault_locator_check.cpp: run each script through AutonomyLoop on a draft branch, classify the steps, require the expected code per script, `unclassified` with the raw code for the probe, and count sums equal to faults plus failure steps
- [X] T011 [US2] Implement classifyStep and countFaults in src/orchestration/autonomy_faults.cpp
- [X] T012 [US2] Implement classifyAlbum over the MG-695/703/746/759 report JSON (album_track, album_seam) with a constructed report case in fault_locator_check.cpp

## Phase 5: User Story 3 - frozen, documented taxonomy (P2)

**Independent test**: `ctest --preset windows-msvc-release -R "^core\.r6_auto_failure_taxonomy$"`

- [X] T013 [US3] Write tests/r6/autonomy/faults/failure_taxonomy_check.cpp: table == the table parsed from docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md; taxonomyHash() == pinned value; a planted renamed copy of the table changes the hash (detected); prints `r6_auto_failure_taxonomy: OK codes=24 version=mg-763/1`
- [X] T014 [US3] Write docs/lab/engineering/rounds/round6/contracts/autonomy-failure-taxonomy.md (the deliverable table)

## Phase 6: Polish

- [X] T015 Add the pins-manifest class for the new script fixtures (`cmake -DCLASS=pins -P cmake/goldens_update.cmake` on a clean tree)
- [X] T016 Run the SC-005 ctest line and the MG-758..764 autonomy tests; record results in plan.md Known issues

## Dependencies

T002 -> T003 -> T004 -> US1 (T005 -> T006 -> T007 -> T008) -> US2 (T009 [P with T005..T008], T010 -> T011 -> T012) -> US3 (T013 -> T014) -> T015 -> T016. US3 can start after T006 (needs the table only).

## Parallel opportunities

T009 (fixtures) beside US1; T014 (doc) beside T013.

## Implementation strategy

MVP is US1 (located musical faults for the loop's repair); US2 adds counts; US3 freezes the table before E29.

## Phase 7: Convergence

- [X] T017 Extend fault_locator_check.cpp: run a process script whose loop locates faults with a DecisionLog attached, read the records back and require every record whose step carries a fault to have `fault.code` from the taxonomy, and per-code counts rebuilt from the log records alone to equal countFaults of the run per FR-006 (partial)
