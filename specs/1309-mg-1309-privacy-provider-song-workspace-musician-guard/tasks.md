# Tasks: Warn when a song workspace sits in a synced cloud folder (MG-1309)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/sync-folder.md
**Tests**: requested (ledger test name, planted fault).

**CTest regex** (MG-1309a): `^backlog\.cap_0023\.|^core\.workspace_durability_standalone$|^test_workspace_durability$|^core\.composer_quickstart$`

**Planted faults** (test-only switches in the new checks):
- PF-1 sync step skipped: `assessDurability` ignores `request.syncFolder`; both new tests fail (no `sync_folder` in the report or the stored payload).
- PF-2 substring match: the rule matches names that merely contain a sync name; the look-alike case (`My Dropbox notes`, `Boxes`, `OneDriveX`) fails.
- PF-3 path in the record: the payload carries the matched folder name; the payload check (no path, no name) fails.

## Phase 1: Setup

- [ ] T001 Re-read `include/midigenesis/workspace/durability.h:28-57`, `src/workspace/durability.cpp:39-88`, `src/workspace_qt/sqlite_store.cpp:1749-1770,2022-2031`, `src/composer/quickstart.cpp:55-74,140-192` and `tests/core_standalone/composer_quickstart_check.cpp:150-158`.

## Phase 2: Foundational

- [ ] T002 Add `kSyncFolderWarning = "sync_folder"`, `DurabilityRequest.syncFolder` (bool, default false) and `std::optional<std::string> syncFolderComponent(std::string_view utf8Path)` to `include/midigenesis/workspace/durability.h` (comment: "pure text; never probes").
- [ ] T003 Implement `syncFolderComponent` in `src/workspace/durability.cpp`: split on `\` and `/`; ASCII lower case; whole name equal to `onedrive`, `dropbox`, `google drive`, `icloud drive`, `iclouddrive`, `box`, or starting with `onedrive - `; return the first match as written.

## Phase 3: User Story 1 - the record says it sits in a synced folder (P1) MVP

- [ ] T004 [US1] In `assessDurability` (`src/workspace/durability.cpp:42`), right after the network warning and before the read-only return: `if (request.syncFolder) r.warnings.emplace_back(kSyncFolderWarning);`.
- [ ] T005 [US1] In `src/workspace_qt/sqlite_store.cpp:2023` build the request with `syncFolderComponent(path).has_value()` as the fourth field.
- [ ] T006 [US1] In `src/composer/quickstart.cpp` replace `syncFolderName` (:70-74) and its loop (:187-191) with `if (auto n = ws::syncFolderComponent(p)) warning("composer.location.sync_folder", "'" + *n + "' is a synchronised folder: syncing a live song database can damage it; prefer a local folder and archive export.");` (message byte-identical; include `midigenesis/workspace/durability.h`).
- [ ] T007 [P] [US1] Write `tests/core_standalone/mg1309_sync_folder_check.cpp` (Qt-free): the 7 names plus `C:\users\me\onedrive\m` flagged (8 of 8), and the Clarifications Q1 path `C:\Users\me\OneDrive\Documents\Songs\workspace.sqlite` flagged, the 4 look-alikes (`My Dropbox notes`, `Boxes`, `OneDriveX`, `C:\Music\local`) not (0 of 4), a POSIX `/home/me/Dropbox/x` flagged; `assessDurability` with network and sync gives `{network_location, sync_folder}`; read-only also carries it; `durabilityEventPayload` holds `"sync_folder"` and no folder name; a local request's payload equals the pre-change golden string (SC-003); PF-1, PF-2, PF-3.
- [ ] T008 [US1] Write `tests/workspace_qt/mg1309_sync_folder_record_test.cpp` (QtTest): open a real store in `<QTemporaryDir>/OneDrive/song/workspace.sqlite`; the latest `durability.verified` payload lists `sync_folder`; reopen unchanged adds no record; close the store (destroy it so the write-ahead log is checkpointed), copy `workspace.sqlite` to `<tmp>/local/song` and open the copy: a new record without `sync_folder`, the earlier record unchanged; a read-only open writes nothing; PF-1.
- [ ] T009 [US1] Register in `tests/privacy_provider_r7.cmake`: outside the Qt guard `mg_test_program(mg_core_tests mg1309_sync_folder_check core_standalone/mg1309_sync_folder_check.cpp)` linked to mg_core, test `backlog.cap_0023.ac01_warn_project_synced_cloud_folder` (PASS "mg1309_sync_folder_check: OK"); inside the Qt guard the record test linked to `mg_workspace_qt Qt6::Test Qt6::Core`, AUTOMOC, test `backlog.cap_0023.ac01_record`, offscreen environment as the guard's other tests.

## Phase 4: User Story 2 - the studio shows the warning (P2) - split MG-1309b, not in this group

- [ ] T010 [US2] (MG-1309b) After `attachWorkspace` succeeds (`src/gui/document.cpp:806`), when `store->durability().warnings` holds `sync_folder`, emit one signal; `src/gui/notification_area.cpp` shows one warning (risk plus "prefer a local folder and archive export"); offscreen test `backlog.cap_0023.ac01_studio_warning` with a `Dropbox` folder and a local one.

## Phase 5: Polish

- [ ] T011 Build through the build token; run the regex through the test token; enable each planted fault once.
- [ ] T012 Confirm the quick start test and `core.workspace_durability_standalone` pass unchanged, mg_core links no Qt, no metric rows, and no stored record is rewritten.

## Dependencies

T001 → T002 → T003 → T004 → T005, T006 → T007 ‖ T008 → T009 → T011 → T012. T010 is MG-1309b and waits for T004.

## Parallel

T007 and T008 (different files). T005 and T006 (different files) after T004.

## Strategy

MVP: US1 (MG-1309a), about 1.5 h. US2 is MG-1309b (about 1 h, src/gui). 12 tasks in all (US1 6, US2 1).
