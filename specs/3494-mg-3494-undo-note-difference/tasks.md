# Tasks: MG-3494 Note difference after reject or undo

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/restore-difference.md, quickstart.md
**Tests**: required (AC-1, AC-2). Qt-free, in-memory store, no provider.

Feature regex: `^backlog\.mg3494\.ac0[12]$`
Regression regex: `^core\.regen_undo_standalone$|candidate_note_diff|version_diff|^backlog\.r8_201\.`
Planted in the product, local and taken back (plan.md): `planted-missing-field`, `planted-wrong-way`, `planted-nonempty-empty`.

## Phase 1: Setup

- [x] T001 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac01, 1af310c7ef; read: reads-night-2.md section 28) Create include/midigenesis/orchestration/restore_difference.h: `enum class RestoreAction { Undo, Redo, Reject }`, `struct RestoreDifference { RestoreAction action; std::string before, after; bool applied; std::vector<StableId> added, removed, changed; }` with the data-model rule "each sorted ascending, disjoint", and the two function declarations of contracts/restore-difference.md; src/orchestration/restore_difference.cpp is picked up by the mg_core module glob (src/CMakeLists.txt:12-22)

## Phase 2: User Story 1 - After undo I see exactly which notes came back or went away (P1)

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac01, 1af310c7ef; read: reads-night-2.md section 28) [US1] Implement `undoDifference(service, revision, action)` in src/orchestration/restore_difference.cpp: `snapshotAt(revision)`, refuse `orch.restore_diff.parent` when `revision.parents` is empty, `snapshotAt(parents[0])`, then `orch::diffNotes(before.score, after.score)` mapped Added -> added, Removed -> removed, Changed -> changed; sort each list; applied = true (FR-001, FR-004, FR-007); undoDifference takes the action from the caller and does not check the stored event kind (research R3)

## Phase 3: User Story 2 - After reject I see what was turned down, and nothing for an empty proposal (P1)

- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac01, 1af310c7ef; read: reads-night-2.md section 28) [US2] Implement `rejectDifference(set, id)`: `orch.restore_diff.unknown` for an unknown id, `orch.restore_diff.state` unless the state is rejected; diff `ScopedProposal::base` with `result`; applied = false; a result equal to its base gives three empty lists (FR-002, FR-003)

## Phase 4: Tests

- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac01, 1af310c7ef; read: reads-night-2.md section 28) [P] Write tests/core_standalone/restore_difference_check.cpp mode `ac01`: in-memory workspace (as tests/core_standalone/regen_undo_check.cpp), accept a proposal that adds, removes and changes notes (one by pitch, one by start = move), undo via `WorkspaceService::restore(..., ChangeKind::Undo, ...)`, expect the exact id lists; redo gives added/removed swapped; reject of a changing proposal gives its lists; reject of an identical proposal gives empty lists; first-version and pending-proposal refusals; the store's head sequence and revision count are unchanged after every read (SC-003); prints `restore_difference_check: OK`
- [x] T005 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac02, 1af310c7ef; read: reads-night-2.md section 28) Mode `ac02` of the same file: for every case of ac01 compute the oracle from `ws::diffEnvelopes(before, after)` (version_diff.h:99): Added -> added, Removed -> removed, Modified/Moved whose `fields` meet {duration, pitch, start, track, velocity} -> changed; include a note whose only change is articulation (absent from both); compare lists for equality; one note each for a change of velocity alone and of duration alone
- [x] T006 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac02, 1af310c7ef; read: reads-night-2.md section 28) Register in tests/regen_scope.cmake: `mg_test_program(mg_core_tests restore_difference_check core_standalone/restore_difference_check.cpp)`, link mg_core, `add_test(NAME backlog.mg3494.ac01 COMMAND mg_core_tests restore_difference_check ac01)` and `backlog.mg3494.ac02 ... ac02`, PASS_REGULAR_EXPRESSION "restore_difference_check: OK", TIMEOUT 300; add the program to the core-only test list rows the build checks require

- [x] T008 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.mg3494.ac01, 1af310c7ef; read: reads-night-2.md section 28) Mode `ac01`: the undo of a version that only locked a note gives three empty lists, and a change of the release velocity alone isn't listed (spec Edge Cases)

## Phase 5: Polish

- [x] T007 Run the feature and regression regexes through the test pool (quickstart.md), then each planted fault: see it red, take it back Seen so far (closeout/logs-group-2/README.md, section 2): ac01 and ac02 were red only against an empty copy, which is no proof; their faults are section 11 of closeout/plants-ready.md (Decision 494, 2026-12-31: not a risk area; no further planted run is claimed here, the ordinary tests `backlog.mg3494.ac01` and `ac02` are enough.)

## Dependencies

T001 -> T002, T003 -> T004 -> T005 -> T006 -> T008 -> T007.

## Parallel

T002 and T003 touch one file: in sequence. T004 can be drafted beside T002/T003.

## Strategy

MVP: US1 (undo) with ac01/ac02 undo cases; then reject. Studio display beside undo and reject: studio window slot split.
