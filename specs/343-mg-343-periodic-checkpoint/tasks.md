# Tasks: MG-343 Periodic checkpoint

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checkpoint-scheduler.md, quickstart.md
**Tests**: required (constitution V, test-first). Real validation (a person typing in the studio and killing it) is
optional and not claimed; evidence is automated.

## Phase 1: Setup

- [X] T001 Register `core.workspace_checkpoint_standalone` (tests/core_standalone/workspace_checkpoint_check.cpp, mg_core only, PASS regex "workspace_checkpoint_check: OK") in tests/workspace_saving.cmake
- [X] T002 Add include/midigenesis/workspace/checkpoint_scheduler.h with the contract declarations (interval 10000, bounds 2000..60000) and stubs in src/workspace/checkpoint_scheduler.cpp

## Phase 2: Foundational

- [X] T003 Write the red-phase core check tests/core_standalone/workspace_checkpoint_check.cpp and record the failing run in .autonomy/evidence/MG-343/red-phase.log

## Phase 3: User Story 1 - drafts kept every few seconds (P1)

- [X] T004 [US1] Tests: clean scheduler writes 0 checkpoints over 120 s; dirty draft written at exactly 10 s (not 9.999 s); same text not dirty; 60 s typing every 100 ms -> 6 checkpoints; options outside 2000..60000 refused with ws.checkpoint.options (FR-001, FR-002, SC-001, SC-002)
- [X] T005 [US1] Implement create (loads latestDrafts), setDraft, eraseDraft, nextDue, tick in src/workspace/checkpoint_scheduler.cpp

## Phase 4: User Story 2 - stage and close at once (P1)

- [X] T006 [US2] Tests: stage when clean still writes reason stage; close writes reason close with the drafts; saveNow writes reason manual; a new scheduler restores the stored bundle (FR-003)
- [X] T007 [US2] Implement stage, close, saveNow in src/workspace/checkpoint_scheduler.cpp

## Phase 5: User Story 3 - failures visible, paid work paused (P1)

- [X] T008 [US3] Tests: failNextCommitForTest at the due tick -> error sticky, dirty kept, no checkpoint stored, criticalPersistenceAvailable false, next attempt only one interval later, then success clears the error; read-only store -> ws.service.read_only without pausing paid work; a successful checkpoint while a manual edit is pending leaves the badge Pending (FR-004, FR-009, SC-003)
- [X] T009 [US3] Implement failure handling (tracker failed unless read-only; success never calls committed) in src/workspace/checkpoint_scheduler.cpp

## Phase 6: User Story 4 - edits and AI results never wait for the timer (P1)

- [X] T010 [US4] Tests: reserved keys candidate.*, proposal.*, result.* refused with ws.checkpoint.kind; an MG-342 autosave edit is a version at 500 ms while the draft checkpoint waits for 10 s; 60 s of ticks add no versions; the checkpoint names the stored head (FR-005, FR-006, SC-004)
- [X] T011 [US4] Studio integration in src/gui/document.{h,cpp}: scheduler while attached (created after attach, writes an "open" stage checkpoint when writable); saveDraft(key, text, reason) routed through it; setDraftDirty; checkpointStage/checkpointClose; 1 s QTimer tick from QElapsedTimer; failures emit saveStateChanged; draft() reads the overlay
- [X] T012 [US4] src/gui/mgl_editor.cpp marks `mgl.source` dirty on text changes; src/gui/composer_session.cpp persist() uses reason stage; src/gui/mainwindow.{h,cpp} option checkpointIntervalMs (default 10000) and close checkpoint after the autosave flush on close
- [X] T013 [US4] GUI test tests/gui/test_studio_checkpoint.cpp on a real temporary workspace: open stage checkpoint, MGL text kept by the timer without Save draft (short interval), restored on reopen, close checkpoint on close, no versions added by checkpoints (FR-008)

## Phase 7: Polish

- [X] T014 [P] Research note docs/round3/research/mg-343-periodic-checkpoint.md; sources S642 (Office crash protection / AutoRecover), S643 (QElapsedTimer) registered with inventory rows; research checks
- [X] T015 Release build, targeted ctest, Qt-free core build + ctest; logs and README in .autonomy/evidence/MG-343/
- [X] T016 Commit MG-343 scoped

## Dependencies

T001-T003 first; US1 -> US2 -> US3 share checkpoint_scheduler.cpp; US4 integration after; Polish last.

## Parallel opportunities

T014 parallel with T011-T013.

## Implementation strategy

Core scheduler (US1-US3) first, then studio integration (US4).

## Phase 8: Convergence

- [X] T017 Assert in tests/gui/test_studio_checkpoint.cpp that the close checkpoint carries the session.view draft (studio view as session metadata) per Clarifications/FR-008 (partial)
