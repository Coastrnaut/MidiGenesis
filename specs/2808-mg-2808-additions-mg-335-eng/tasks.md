# Tasks: MG-2808 Free space and last saved on the studio status bar

**Input**: spec.md, plan.md, data-model.md, contracts/storage-status.md, research.md, quickstart.md

## Phase 1: Setup

- [ ] T001 Register `workspace_storage_status_check` (mg_core_tests) as CTest `core.workspace_storage_status` (PASS "workspace_storage_status_check: OK") in tests/workspace_import.cmake

## Phase 2: Foundational

- [ ] T002 Add `SavedAt{version, when}`, `StorageStatus{low, text, accessible}` and `describeStorage(optional<uint64_t> freeBytes, uint64_t minFreeBytes, const optional<SavedAt>&)` ("low" = "freeBytes known and < minFreeBytes") in include/midigenesis/workspace/health.h and src/workspace/health.cpp

## Phase 3: User Story 1 - space and last save at a glance (P1)

- [ ] T003 [US1] Core test: normal sentence with GB and MB, unknown free space, nothing saved yet, accessible text, in tests/core_standalone/workspace_storage_status_check.cpp
- [ ] T004 [US1] `StorageStatusLabel` (objectName `storageStatusLabel`, Tab focus, accessible name, hidden without a workspace, injectable space probe, refresh on `saveStateChanged` and a 60 s timer, time "HH:mm" today else "yyyy-MM-dd HH:mm") in src/gui/storage_status.h and src/gui/storage_status.cpp
- [ ] T005 [US1] Install the label beside `backupStatusLabel` and route its warning to the status message in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - warned before space runs out (P1)

- [ ] T006 [US2] Core test: below, at and above the margin; planted faults (`<=` in place of `<`, missing warning words) fail the oracle, in tests/core_standalone/workspace_storage_status_check.cpp
- [ ] T007 [US2] GUI test: attached workspace with an injected probe shows the sentence and version, a save moves the version, low space posts the warning once per crossing, no workspace hides the label, Tab focus and accessible name, in tests/gui/test_storage_status.cpp

## Phase 5: Polish

- [ ] T008 Build mg_core_tests and mg_studio_tests; run `^(core\.workspace_storage_status|test_storage_status|test_studio_backup)$`; run mg_repo_check ux-capability, ia-catalogue and panel-reference

## Dependencies

T001-T002 first; T003-T005 after T002; T006-T007 after T004-T005; T008 last.
