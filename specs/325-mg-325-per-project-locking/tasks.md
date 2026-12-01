# Tasks: MG-325 Per-project locking

**Input**: specs/325-mg-325-per-project-locking/ (plan, spec, data-model, contracts/project-lock.md)
**Tests**: required (constitution V), written first; two real processes.

## Phase 1: Setup

- [X] T001 Confirm mg_workspace_qt (MG-323) builds and SqliteOptions::readOnly is available

## Phase 2: Foundational (tests first)

- [X] T002 Declare LockStatus, LockHolder ("pid uint32, appVersion <= 32 bytes, session 32 hex, state held/released"), LockDiagnosis, LockAttempt, ProjectLock, OpenedWorkspace, openWorkspaceDirectory and tryUpgrade in include/midigenesis/workspace_qt/project_lock.h
- [X] T003 [P] Write tests/tools/workspace_lock_holder.cpp: opens a workspace directory as writer (creating the workspace if new), prints "holding <pid>", then on stdin "release" releases cleanly and exits 0 (exit 3 if it could not become writer)
- [X] T004 [P] Write tests/workspace_qt/test_workspace_lock.cpp: second process read-only with holder pid/version/start time, edits refused, reads work; takeover refused while held; takeover after clean release; killed holder -> next open is writer within 5 s and reports the crashed session; same-process double open; unreadable description; missing directory; description keys exactly schema/pid/app/appVersion/startedAt/session/state (no host, user or path)
- [X] T005 Register test_workspace_lock (RUN_SERIAL) and workspace_lock_holder in tests/CMakeLists.txt; red phase .autonomy/evidence/MG-325/red-phase-build.log

## Phase 3: User Story 1 - read-only second opener (P1)

- [X] T006 [US1] Implement ProjectLock::tryAcquire (CreateFileW OPEN_ALWAYS with read/write/delete sharing; LockFileEx exclusive + fail-immediately on 1 byte at offset 2^40; read description; on success write own description with FlushFileBuffers) and openWorkspaceDirectory (writable store when acquired, read-only store plus diagnosis otherwise) in src/workspace_qt/project_lock.cpp

## Phase 4: User Story 2 - explicit handoff (P1)

- [X] T007 [US2] Implement release (state released, flush, UnlockFileEx, close; idempotent; destructor) and tryUpgrade (reacquire; reopen the store writable; update diagnosis)

## Phase 5: User Story 3 - crashed session diagnosed (P1)

- [X] T008 [US3] Report previousSessionCrashed when an acquired lock's previous description says held; report unreadable descriptions; never write the description without holding the lock

## Phase 6: Polish

- [X] T009 Write docs/round3/research/mg-325-per-project-locking.md (S471, S474, S475, S476)
- [X] T010 Build Release -j 16, targeted ctest, core-only build; logs to .autonomy/evidence/MG-325/
- [X] T011 Commit MG-325 scoped (no ledger edits)

## Dependencies

T001 -> T002 -> T003/T004 [P] -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Implementation strategy

MVP = US1 + US3 (no two writers, no permanent stale lock); US2 adds the handoff.
