# Tasks: MG-346 Startup recovery

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/startup-recovery.md, quickstart.md
**Tests**: required (constitution V). Real validation (a real crash or power loss followed by a person recovering) is
optional and not claimed; evidence uses a simulated stop (objects dropped without the close sequence).

## Phase 1: Setup

- [X] T001 Register `core.workspace_recovery_standalone` (tests/core_standalone/workspace_recovery_check.cpp, mg_core only) in tests/workspace_saving.cmake; GUI test tests/gui/test_studio_recovery.cpp (globbed; RUN_SERIAL)
- [X] T002 Add include/midigenesis/workspace/startup_recovery.h (contract) and stubs in src/workspace/startup_recovery.cpp

## Phase 2: Foundational

- [X] T003 Write the red-phase core check and GUI test; record failing runs in .autonomy/evidence/MG-346/red-phase*.log

## Phase 3: User Story 1 - after a crash I get my song back (P1)

- [X] T004 [US1] Core test: simulated stop (session-start stage checkpoint, drafts in a timer checkpoint, a session with a running task with a dispatch intent and a running task without, a pending proposal from a RequestJournal receipt, a dispatched attempt without a result) -> condition dirty with reasons; scan writes nothing (version/event/checkpoint counts equal); head/drafts/proposals/next task reported; recoverSession -> running tasks interrupted/uncertain, attempt uncertain, score/drafts/proposals unchanged, pending decision listed; stand-in sender count unchanged (FR-001..FR-005, SC-001, SC-002)
- [X] T005 [US1] Implement scanRecovery and recoverSession in src/workspace/startup_recovery.cpp ("dirty when tasks were left running, or the last checkpoint is not a close checkpoint, or the close does not name the head")

## Phase 4: User Story 2 - a normal close opens silently (P1)

- [X] T006 [US2] Core test: MG-345 close with no tasks -> clean, no attention; close that interrupted tasks -> interrupted, next task named; versions stored after the close -> dirty; no checkpoint at all -> clean with a note; read-only service: scan works, recover refused (ws.service.read_only) (FR-001, SC-003)

## Phase 5: User Story 3 - look without changing, or export (P2)

- [X] T007 [US3] Studio integration in src/gui/document.{h,cpp}: scan before the session-start marker; recovery decider (RecoveryChoice{action, exportPath}); Recover -> recoverSession; Open read-only -> reopen the store read-only; Export -> write the head to a new .mgproj (refuse an existing path with ws.recovery.exists) then open read-only; recoveryScan() accessor (FR-003, FR-006, FR-007)
- [X] T008 [US3] src/gui/mainwindow.cpp default decider: accessible QMessageBox (Recover / Open read-only / Export...) with mnemonics; status message with the condition, next task and pending proposals; smoke test path never prompts (no decider -> Recover) (NFR-003)
- [X] T009 [US3] GUI test tests/gui/test_studio_recovery.cpp on real files: document dropped without shutdown -> reopen offers recovery (decider called once, condition dirty); Recover shows the same score and drafts and the pending proposal; Open read-only leaves the database file bytes unchanged; Export writes a .mgproj equal to the head and refuses an existing file; a normal close -> no prompt (SC-001..SC-004)

## Phase 6: Polish

- [X] T010 [P] Research note docs/round3/research/mg-346-startup-recovery.md; sources S648 (Application Recovery and Restart), S649 (Registering for Application Recovery) with inventory rows; research checks
- [X] T011 Release build, targeted ctest, Qt-free core build + ctest; logs and README in .autonomy/evidence/MG-346/
- [X] T012 Commit MG-346 scoped

## Dependencies

T001-T003 first; core (US1, US2) before studio (US3); Polish last.

## Parallel opportunities

T010 parallel with T007-T009.

## Implementation strategy

Core scan/recover with US1+US2 tests, then studio actions and tests.
