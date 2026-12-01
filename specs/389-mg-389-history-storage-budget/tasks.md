# Tasks: MG-389 History storage budget

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/storage-budget.md](contracts/storage-budget.md)
**Tests**: required (test-first; red-phase log in .autonomy/evidence/MG-389/red-phase.log)

## Phase 1: Foundational (tests first)

- [ ] T001 Declare deleteBranch/deleteRevision/deleteBlob (default ws.store.not_supported) in include/midigenesis/workspace/store.h; declare the storage_budget.h API and WorkspaceService::cleanupCandidates
- [ ] T002 Write tests/core_standalone/workspace_storage_budget_check.cpp (fixture per plan) and register `core.workspace_storage_budget_standalone` in tests/workspace_alternatives.cmake
- [ ] T003 Stubs; build; record the failing run in .autonomy/evidence/MG-389/

## Phase 2: User Story 1 - report (P1)

- [ ] T004 [US1] measureStorage in src/workspace/storage_budget.cpp: kinds, versions, referenced/stored/shared, growth per version, candidates and candidate-only bytes, drafts; one snapshot
- [ ] T005 [US1] Checks: restore adds 0 bytes; shared = referenced - stored; growth sums to stored version bytes; nothing written

## Phase 3: User Story 2 - budget and warnings (P1)

- [ ] T006 [US2] currentBudget / setStorageBudget ("limit 1 MiB..1 TiB, percent 1..99", person only, storage.budget event) / budgetLevel
- [ ] T007 [US2] Checks: exact thresholds ok / approaching / over; level computation removes nothing; budget survives service re-open; invalid budget and assistant refused

## Phase 4: User Story 3 - explicit cleanup (P2)

- [ ] T008 [US3] Memory store and SQLite adapter implement deleteBranch/deleteRevision/deleteBlob with referential checks (src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp)
- [ ] T009 [US3] cleanupCandidates eligibility with reasons and rejected mark; previewCleanup with unique blobs and code; WorkspaceService::cleanupCandidates in one transaction with history.cleanup record
- [ ] T010 [US3] Checks: each reference kind gives its reason; cleanup frees exactly the previewed bytes; world of every other branch, name and content unchanged; kept versions decode; graph clean; stale code, ineligible, empty, read-only and assistant refused with nothing removed
- [ ] T011 [US3] Dependency rule `workspace-writes-service-only` covers the delete calls (docs/architecture/dependency-rules.json); edit-path row for cleanup

## Phase 5: Studio and docs

- [ ] T012 src/gui/storage_dialog.{h,cpp}, StudioDocument storage methods, Tools > Storage and cleanup..., budget level in the status bar after attach when approaching or over
- [ ] T013 tests/gui/test_studio_storage.cpp (real SQLite workspace cleanup, integrity report clean, reopen; window command) RUN_SERIAL
- [ ] T014 [P] Sources S802, S803; docs/round3/research/mg-389-history-storage-budget.md; keyboard.md, capability map, UX inventory
- [ ] T015 Release build, targeted ctest, Qt-free core build and core ctest; evidence README

## Dependencies

T001-T003 -> US1 -> US2 -> US3 -> Studio -> docs/verification.
