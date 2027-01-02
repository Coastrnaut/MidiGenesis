# Converge (first look, the builder's own): MG-1309

2026-12-31, branch feat/night-group-3 at f618e7ba0f. By reading only: nothing was built or run on this branch.

"Core" is `backlog.cap_0023.ac01_warn_project_synced_cloud_folder`, "files" is `backlog.cap_0023.ac01_record` (`test_sync_folder_record`).

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `openImpl` in src/workspace_qt/sqlite_store.cpp judges the full path; `assessDurability` in src/workspace/durability.cpp adds the warning | core (writable, read-only, refused), files (recordFollowsTheFolder, relativePathInsideASyncedFolder, lookAlikeFolderRecordsNothing) | written, not run |
| FR-002 | `mg::locationRisk` in include/midigenesis/core/song_location.h, the rule of MG-1315 | core (8 names, 4 look-alikes) | written, not run |
| FR-003 | durability.cpp: `sync_folder` after `network_location`; the payload has the code only | core (order, literal payload) | written, not run |
| FR-004 | no writer of old records in the diff; a record is added only when the report differs | files (reopened unchanged; copied to a local folder), core (local payload equals the old literal) | written, not run |
| FR-005 | the warning changes neither class nor refusal | core | written, not run |
| FR-006 | met by MG-1315; nothing built here | `test_mg1315_synced_open_notice`, not run here | holds by reading |
| FR-007 | temporary folders only | read in both tests | holds by reading |

Expected on the test commit (9d74394b7c): both tests do not compile or fail, because `syncFolder` is missing there. The code is 65e0020420. The planted
fault of SC-002 is not run (decision 484).

Open: every box, for a reader or a log (T007 first), and an outside converge. Gaps found: none, so no task was added.
