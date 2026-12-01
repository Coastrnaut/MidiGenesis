# Tasks: MG-563 Disk full and access failure

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/autosave-confirmation.md
**Tests**: required (constitution V, test-first; red logs in .autonomy/evidence/MG-563/)

## Phase 1: Setup

- [X] T001 Create tests/fault_storage.cmake and include it from tests/CMakeLists.txt (after workspace_saving.cmake)
- [X] T002 [P] Add research note docs/round3/research/mg-563-disk-full-and-access-failure.md and source S920 to docs/research/sources.json and docs/research/source-register.md (reuse S550)

## Phase 2: Foundational

- [X] T003 Add test hook `MemoryWorkspaceStore::reportNextCommitFailedForTest()` declaration in include/midigenesis/workspace/store.h (stub that does nothing yet, so the red test compiles)

## Phase 3: User Story 1 - never a false "saved" (P1)

- [X] T004 [US1] Write Qt-free check tests/core_standalone/fault_autosave_uncertain_check.cpp: commit published but reported failed -> badge failed; retry -> saved with the stored head token, versions +1 exactly once, `confirmed == true`; a different head music (another writer) -> MG-342 refusal unchanged; register `core.fault_autosave_uncertain_standalone` in tests/fault_storage.cmake
- [X] T005 [US1] Write tests/workspace_qt/test_fault_disk_access.cpp slot `injectionMatrix`: codes {ws.store.disk_full, ws.store.io, ws.store.permission, ws.store.busy} x every statement index (dry-run count) x {Before, After}; after each injection assert invariant I1 with an independent read-only oracle, then retry and assert saved, versions == before + 1, integrity clean
- [X] T006 [US1] Record red-phase logs (build + both tests failing) in .autonomy/evidence/MG-563/red-phase*.log
- [X] T007 [US1] Implement the hook in src/workspace/store.cpp (publish then report ws.store.io)
- [X] T008 [US1] Implement confirmation in src/workspace/autosave.cpp and `FlushResult::confirmed` in include/midigenesis/workspace/autosave.h per contracts/autosave-confirmation.md
- [X] T009 [US1] Slot `quotaPartWay`: page limit a few pages above current; growing edits until refused; I1 after every edit; earlier saves remain; lift limit, retry saves once

## Phase 4: User Story 2 - recover and export offered (P1)

- [X] T010 [US2] Slot `recoverAndExportOffered`: for each kind the classified message/action are non-empty and path-free, `saveBadge(view).retryOffered`, writeRecoveryCopy outside the song folder loads equal to the shown music, exportArchive + inspectArchive verify and the archive head equals the last saved head (not the unsaved edit)

## Phase 5: User Story 3 - real access faults (P2)

- [X] T011 [P] [US3] Child tool tests/tools/fault_lock_holder.cpp (contract: prints `locked`, waits for stdin line, rolls back, prints `released`)
- [X] T012 [US3] Slot `lockHeldByAnotherProcess`: busy failure, I1, archive export succeeds while locked, release, retry saves once
- [X] T013 [US3] Slot `permissionFaults`: read-only attribute; explicit deny-write ACE on the file; deny add-file ACE on the folder (journal cannot be created); each typed, nothing written, ACL restored by a scope guard, oracle unchanged

## Phase 6: User Story 4 - checkpoints (P3)

- [X] T014 [US4] Slot `checkpointFaults`: CheckpointScheduler timer checkpoint failing under the hook for each code: view.error sticky, draft kept dirty, tracker failed and critical persistence unavailable, never saved; after removal a checkpoint succeeds and clears only its own failure

## Phase 7: Polish

- [X] T015 Release build + targeted ctest, core-only Release build + targeted core ctest; logs and README in .autonomy/evidence/MG-563/
- [X] T016 Run `python -I scripts/research_check.py` and `ctest -R "^(governance|docs)\."`

## Dependencies

T001-T003 -> T004/T005 -> T006 -> T007/T008 -> T009..T014 -> T015/T016. US2-US4 depend on the shared test fixture of US1.

## Optional real validation (not automated)

A physically full volume, a real NTFS quota and a network share are owner-only checks; not claimed.
