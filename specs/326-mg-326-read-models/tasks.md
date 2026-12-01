# Tasks: MG-326 Read models

**Input**: specs/326-mg-326-read-models/ (plan, spec, data-model, contracts/read-model.md)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-322 service and MG-324 writer queue are on the branch

## Phase 2: Foundational (tests first)

- [X] T002 Declare TrackSummary, ReadModel, ReadModelPtr, buildReadModel, RenderTicket and ReadModelPublisher in include/midigenesis/workspace/read_model.h; declare WriterQueue::setPublisher in include/midigenesis/workspace/writer_queue.h
- [X] T003 [P] Write tests/core_standalone/workspace_read_model_check.cpp: held model byte-identical after later commits and still verifies; stale render discarded, current render accepted; equal-content restore makes older tickets stale; out-of-order publish ignored; unpublished branch returns null; subscriber notified after publication, throwing subscriber isolated, unsubscribe; track summaries agree with the score; writer queue publishes after commit/restore/branch creation only on success; concurrent loads during publications all verify
- [X] T004 [P] Extend tests/workspace_qt/test_workspace_writer.cpp with a publication-after-commit case on the SQLite store
- [X] T005 Register core.workspace_read_model_standalone in tests/CMakeLists.txt; red phase .autonomy/evidence/MG-326/red-phase-build.log

## Phase 3: User Story 1 - one exact version per view (P1)

- [X] T006 [US1] Implement buildReadModel and ReadModelPublisher (per-branch current model, forward-only publish by sequence, shared read-only references) in src/workspace/read_model.cpp
- [X] T007 [US1] Implement WriterQueue::setPublisher and publication after successful commit/restore/createBranch on the writer thread in src/workspace/writer_queue.cpp

## Phase 4: User Story 2 - stale render discarded (P1)

- [X] T008 [US2] Implement beginRender/isCurrent and subscriber notification outside the lock with exception isolation

## Phase 5: User Story 3 - reader-friendly content (P2)

- [X] T009 [US3] Track summaries (id, name, role, channel, notes, locked, muted) and totalNotes in buildReadModel

## Phase 6: Polish

- [X] T010 Write docs/round3/research/mg-326-read-models.md (S473, S477)
- [X] T011 Build Release -j 16, targeted ctest, core-only build and ctest; logs to .autonomy/evidence/MG-326/
- [X] T012 Commit MG-326 scoped (no ledger edits)

## Dependencies

T001 -> T002 -> T003/T004 [P] -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012.

## Implementation strategy

MVP = US1 + US2; US3 enriches the same model.
