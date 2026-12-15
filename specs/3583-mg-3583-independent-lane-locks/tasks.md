# Tasks: Independent per-lane locks (MG-3583)

**Input**: spec.md, plan.md, data-model.md, contracts/lane-locks.md
**Tests**: written and compiled, not run (BUILD-1000). A task that would run a test says "run deferred to the final test run".

## Phase 1: Setup

- [x] T001 Add section MG-3583 to the header comment of tests/core_standalone/lanes_check.cpp

## Phase 2: Foundational

- [x] T002 Add `std::vector<StableId> trackIds;` ("IDs of locked tracks whose name is empty or shared with another track, in song order") to `LockSummary` in include/midigenesis/orchestration/state.h

## Phase 3: User Story 1 - lock one of two same-named lanes (P1)

- [x] T003 [US1] Declare and implement `Result<std::size_t> setLaneLock(Composition&, std::string_view ref, bool locked)` in include/midigenesis/core/lanes.h and src/core/lanes.cpp (findLane errors returned with the song unchanged; same state accepted)
- [x] T004 [US1] lanes_check: 32 lanes with lanes 31/32 named "Horn"; lock by "Horn" refused (lane.ambiguous, unchanged); lock `id:<32's id>` locks only lane 32; edit lane 31 passes checkLocksBeforeSaving; edit lane 32 refused naming "'Horn' (id <n>)"; reorder keeps the lock with the ID (written, not run; run deferred to the final test run)

## Phase 4: User Story 2 - the summary says which lane (P1)

- [x] T005 [US2] Fill `trackIds` in `lockSummaryOf` and write `locks["track_ids"]` only when not empty in `lockSummaryToJson`, src/orchestration/state.cpp
- [x] T006 [P] [US2] Add a `"track:id:<n>"` key per `trackIds` entry in `lockKeys` of src/arrange/templates.cpp and src/workspace/document_bridge.cpp
- [x] T007 [US2] lanes_check: unique-name summary JSON has no "track_ids"; shared-name summary lists the locked ID; moving the lock from lane 31 to 32 changes the summary JSON; empty name listed (written, not run; run deferred to the final test run)

## Phase 5: User Story 3 - reopen and export (P1)

- [x] T008 [US3] lanes_check: lanes 2, 17, 32 locked survive JSON reopen by ID; portSongs on 3 ports keep exactly those locks (written, not run; run deferred to the final test run)

## Phase 6: Polish

- [x] T009 Compile mg_core and lanes_check (--target, build token)
- [x] T010 Run core.lanes (run deferred to the final test run) _[ran: core.lanes Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_
- [x] T011 Tell the lead that src/arrange/templates.cpp and src/workspace/document_bridge.cpp each gained one line (shared areas) (in the group report)

## Dependencies

T002 before T005-T006. US1 independent of US2. US3 uses MG-3582's portSongs.

## Parallel

T003 (lanes) and T005/T006 (orchestration, arrange, workspace) touch different files.

## Strategy

MVP: US1 + US2.

## Phase 7: Convergence

- [x] T012 Write `locks.track_ids` (only when not empty) in the compressed agent context of src/orchestration/context_compression.cpp, which lists locked tracks by name only, per FR-003 (partial)
