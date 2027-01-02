# Tasks: A backup of a very long history stays readable (MG-4084)

**Input**: specs/4084-mg-4084-backup-manifest-too-large/ (spec.md, plan.md, research.md, data-model.md,
contracts/backup-manifest-limits.md, quickstart.md)
**Tests**: requested (each acceptance sentence with a test and a plant).

A box is ticked only after its build and test really ran green.

## Phase 1: Setup

- [ ] T001 Register the test program `mg4084_backup_manifest` in tests/qt/CMakeLists.txt (mg_test_program in mg_qt_tests, link mg_core mg_workspace_qt Qt6::Core, compile definition `MG4084_PROBE="$<TARGET_FILE:mg_qt_tests>"`, CTest `backlog.mg4084.<case>` for ac01 ac01b ac01c_clock ac01c_space ac02 staging_kill disk_full, PASS_REGULAR_EXPRESSION "mg4084_backup_manifest <case>: OK", TIMEOUT 300, RUN_SERIAL off, offscreen environment as mg4167)

## Phase 2: Foundational (blocks every story)

- [ ] T002 Add `kMaxFolderManifestBytes` (256 MiB), `kHistoryLeftOutNote` ("history description left out: too large"), `readBackupManifest(directory, limit = kMaxFolderManifestBytes)`, the `limit` parameter of `manifestFromJson`, `BackupRequest::manifestLimit` (test only, default `kMaxManifestBytes`), `BackupRequest::faultForTest` (test only, default none) and `BackupInfo::historyLeftOut` in include/midigenesis/workspace/backup.h
- [ ] T003 Implement `readBackupManifest` and the limit-aware `manifestFromJson` ("maxBytes = max(limit, 64 MiB), maxElements = 10,000,000 x ceil(limit / 64 MiB)") in src/workspace/backup.cpp; `verifyBackupFolder` and `listBackups` use it
- [ ] T004 Replace restore.cpp's private `readManifest` with `readBackupManifest` in src/workspace/restore.cpp

## Phase 3: User Story 1 - a long history still gets a readable backup (P1)

Independent test: `backlog.mg4084.ac01`, `backlog.mg4084.ac01b`.

- [ ] T005 [US1] Pre-copy estimate in `createBackup` (live summary without history, full-width hash and size; over `manifestLimit` → `ws.backup.manifest` "the backup manifest is too large even without the history description", no folder) in src/workspace/backup.cpp
- [ ] T006 [US1] After the copy: manifest with history; over the limit → without history and `historyLeftOut = true`; still over → refused, staging removed; `faultForTest("copied")` after the copy, `faultForTest("manifest")` before the write and `faultForTest("written")` after the write (before the read-back), in src/workspace/backup.cpp
- [ ] T007 [US1] Read-back: `readBackupManifest(staging, manifestLimit)` must equal the written manifest before the rename, else refused and staging removed, in src/workspace/backup.cpp
- [ ] T008 [P] [US1] CLI `ws backup`: line `history description left out: too large` and JSON `historyLeftOut` in src/cli_ws/ws_cli.cpp
- [ ] T009 [US1] Test cases ac01 (20 kB limit, 100 versions: no history, note, listed, verified, restored; 2 kB limit: refused, 0 folders) and ac01b (the "written" step changes the written manifest so it no longer reads; the read-back refuses it, 0 folders) in tests/workspace_qt/mg4084_backup_manifest.cpp

## Phase 4: User Story 2 - an unreadable or failed backup never costs a good copy (P1)

Independent test: `backlog.mg4084.ac01c_clock`, `backlog.mg4084.ac01c_space`.

- [ ] T010 [US2] Scheduler wait: `retryNotBefore_` set to now + 1 h by a failed scheduled tick, cleared by a success; unreadable folders named `yyyymmddThhmmssmmmZ-xxxxxxxx` newer than the newest readable scheduled backup hold the due time to T + 1 h; in include/midigenesis/workspace/backup_schedule.h and src/workspace/backup_schedule.cpp
- [ ] T011 [US2] Space rule counts readable backups only in `planRotation`; `BackupStatus::invalidBytes`, `lastHistoryLeftOut`; status sentence "N unreadable backup folder(s) (S MB) are kept untouched." and "(history description left out: too large)" in src/workspace/backup_schedule.cpp
- [ ] T012 [US2] Test cases ac01c_clock (failing opener + unreadable folder, 10 ticks 1 min apart: at most 1 attempt, next due >= +1 h) and ac01c_space (2 readable + 1 large unreadable over the limit: both readable kept; status names the size) in tests/workspace_qt/mg4084_backup_manifest.cpp

## Phase 5: User Story 3 - 64 to 256 MiB manifests readable again (P2)

Independent test: `backlog.mg4084.ac02`.

- [ ] T013 [US3] Test case ac02 (valid manifest padded to 70 MiB: listed, verified, restore-checked; over 256 MiB refused) in tests/workspace_qt/mg4084_backup_manifest.cpp

## Phase 6: User Story 4 - interrupted or out-of-space backups leave nothing (P3)

Independent test: `backlog.mg4084.staging_kill`, `backlog.mg4084.disk_full`.

- [ ] T014 [US4] Test cases staging_kill (child process ended at "copied": only `.staging-` left, not listed, scheduler counts 0) and disk_full (`ws.store.disk_full` injected at "copied": refused with that code, 0 folders) in tests/workspace_qt/mg4084_backup_manifest.cpp

## Phase 7: Polish

- [ ] T015 Build mg_qt_tests and ws CLI targets; run `-R "^backlog\.mg4084\."` and the area tests (`backup|restore|archive|r8_185|r8_186|ws_cli|history_portability`) and `ctest --preset agent-ninja-product`
- [ ] T016 Plants, each with its red log in MidiGenesis-tmp/spec-handover/mg-4084/, then reverted: no size check (ac01), no read-back (ac01b), today's due time (ac01c_clock), today's sum (ac01c_space), only the file limit raised (ac02), dot folders listed (staging_kill), staging kept on failure (disk_full)
- [ ] T016b Check FR-012: every new message text has no path (review of the diff; tests print the messages)
- [ ] T017 Renew the generated lists (cmake/regen_generated.cmake, mg_repo_check test-census and test-audit --write) in the last commit

## Dependencies

T001, T002 → T003 → T004 → US1 (T005..T009) → US2 (T010..T012) → US3 (T013) → US4 (T014) → T015 → T016 → T017.
T008 is parallel to T005..T007 (other file). US2's code is independent of US1's; its tests share the test file.

## Implementation Strategy

MVP is US1 + US2 (both P1: the loss); US3 recovers existing copies; US4 guards the added step.
