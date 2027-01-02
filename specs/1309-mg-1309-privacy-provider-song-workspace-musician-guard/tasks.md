# Tasks: Warn when a song workspace sits in a synced cloud folder (MG-1309)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/sync-folder.md

**CTest regex**: `^backlog\.cap_0023\.|^core\.workspace_durability_standalone$|^test_workspace_durability$`

**Planted faults** (patches; run only with the owner's yes):
- PF-1 sync step skipped: `assessDurability` ignores `request.syncFolder`; both new tests fail.
- PF-2 the store judges the path as typed: the relative-path case of the record test fails.
- PF-3 path in the record: the payload carries the folder name; the payload checks fail.
- PF-4 the store never sets the flag: the record test fails (the core test cannot see it).

## Phase 1: Tests first

- [ ] T001 [P] [US1] Write tests/core_standalone/sync_folder_record_check.cpp (Qt-free): the warning after `network_location`, also read-only and
  refused; the class unchanged; the payload without path or name; a local payload equal to the literal written before this change; the 8
  names and the 4 look-alikes of SC-001 through the shared rule
- [ ] T002 [P] [US1] Write tests/workspace_qt/test_sync_folder_record.cpp: a real store in a temporary `OneDrive` folder records it; reopened
  unchanged adds no record; read-only reports it and writes nothing; copied to a local folder one new record without it, the old one
  unchanged; a relative path under a synced folder; a look-alike folder records nothing
- [ ] T003 [US1] Register `backlog.cap_0023.ac01_warn_project_synced_cloud_folder` (tests/workspace/CMakeLists.txt) and
  `backlog.cap_0023.ac01_record` (tests/qt/CMakeLists.txt)

## Phase 2: User Story 1 - the record says it sits in a synced folder (P1)

- [ ] T004 [US1] `kSyncFolderWarning` and `DurabilityRequest.syncFolder` in include/midigenesis/workspace/durability.h; the warning in
  src/workspace/durability.cpp, right after the network warning
- [ ] T005 [US1] src/workspace_qt/sqlite_store.cpp: the request's flag from `mg::locationRisk` of the full path

## Phase 3: User Story 2 - the studio shows the warning (P2)

- [ ] T006 [US2] Nothing to build: MG-1315's notice (tests/gui/test_mg1315_synced_open_notice.cpp) uses the same rule

## Phase 4: Polish

- [ ] T007 Run the regex: red on the test commit, green at the tip; planted faults only with the owner's yes

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T007.
