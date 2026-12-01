# Tasks: MG-350 Disk failure handling

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/disk-fault.md
**Tests**: required (test-first; red phase in `.autonomy/evidence/MG-350/`)

## Phase 1: Setup

- [X] T001 Register `core.workspace_disk_fault_standalone` (tests/core_standalone/workspace_disk_fault_check.cpp) and `test_workspace_disk_faults` (tests/workspace_qt/test_workspace_disk_faults.cpp, RUN_SERIAL) in tests/workspace_saving.cmake; `test_studio_disk_fault` (tests/gui, globbed) RUN_SERIAL
- [X] T002 Research note docs/round3/research/mg-350-disk-failure-handling.md; sources S706, S707

## Phase 2: Foundational

- [X] T003 Header include/midigenesis/workspace/disk_fault.h per contracts/disk-fault.md with a stub src/workspace/disk_fault.cpp; `limitPagesForTest` declaration in include/midigenesis/workspace_qt/sqlite_store.h

## Phase 3: User Story 1 - a failed save never looks saved (P1)

- [X] T004 [US1] Core test: classification table (codes in data-model.md, messages without paths); memory store failNextCommitForTest through EditAutosave: tracker failed, badge not saved, head unchanged, critical persistence unavailable, retry stores once, in tests/core_standalone/workspace_disk_fault_check.cpp
- [X] T005 [US1] Qt test: disk full (limitPagesForTest at current size), locked (second connection BEGIN IMMEDIATE, busy timeout 200 ms), permission (read-only attribute before open), I/O (statement hook at COMMIT, simulated): typed code, tracker failed, head/versions/events unchanged, integrity clean, reopen equal, retry after the fault is removed stores once, in tests/workspace_qt/test_workspace_disk_faults.cpp
- [X] T006 [US1] Red phase log .autonomy/evidence/MG-350/red-phase.log
- [X] T007 [US1] Implement classifyStoreFailure in src/workspace/disk_fault.cpp; limitPagesForTest in src/workspace_qt/sqlite_store.cpp

## Phase 4: User Story 2 - recovery copy (P1)

- [X] T008 [US2] Core test: writeRecoveryCopy new file loads equal; same second → "-2"; workspace folder refused; missing folder refused; suggestRecoveryFolder never inside the workspace, in tests/core_standalone/workspace_disk_fault_check.cpp
- [X] T009 [US2] Implement writeRecoveryCopy / suggestRecoveryFolder (name "[A-Za-z0-9 _-], max 60, default song") in src/workspace/disk_fault.cpp
- [X] T010 [US2] Studio: StudioDocument::saveRecoveryCopy, Edit > Save Recovery Copy... (`actionSaveRecoveryCopy`), save badge tooltip with reason and actions, in src/gui/document.h/.cpp and src/gui/mainwindow.h/.cpp
- [X] T011 [US2] Studio test tests/gui/test_studio_disk_fault.cpp: action exists; recovery copy written and loads equal; locked-file failure → badge tooltip names "Another program" and both actions; after release retry saves

## Phase 5: Polish

- [X] T012 UX inventory regenerated; Release build, targeted ctest, core build/ctest; evidence README (real vs simulated faults) in .autonomy/evidence/MG-350/

## Dependencies

Setup → Foundational → US1 → US2 → Polish.

## Optional real validation (not claimed)

- A physically full or failing drive; network share disconnects.

## Phase 6: Convergence

- [X] T013 Show the classified plain message and action for store-level backup failures in describeBackupStatus (src/workspace/backup_schedule.cpp) with a check in tests/core_standalone/workspace_backup_schedule_check.cpp per FR-001 (partial)
