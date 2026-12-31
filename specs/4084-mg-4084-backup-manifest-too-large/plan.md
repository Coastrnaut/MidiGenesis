# Implementation Plan: A backup of a very long history stays readable, and no good copy is lost for it (MG-4084)

**Branch**: `feat/mg-4084-backup-manifest` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4084-mg-4084-backup-manifest-too-large/spec.md`

## Summary

`createBackup` writes `manifest.json` with no size check, and every reader refuses more than 64 MiB; the scheduler then
retries every 60 s and the space rule deletes readable backups for the bytes of unreadable ones. The fix, in
`src/workspace/backup.cpp`, `src/workspace/backup_schedule.cpp`, `src/workspace/restore.cpp` and their headers, plus one
CLI line:

1. **Two limits** (backup.h): `kMaxManifestBytes` stays 64 MiB and becomes the written-manifest limit and the portable
   archive's entry limit (archive_import.cpp unchanged); new `kMaxFolderManifestBytes` = 256 MiB for reading backup
   folders. `manifestFromJson(text, limit)` checks the size against `limit` and parses with `Json::Limits{maxBytes =
   limit, maxElements scaled by the same factor}`, so the file and JSON limits move together.
2. **One reading step**: new public `readBackupManifest(directory, limit)` (size check, full read, `manifestFromJson`).
   `verifyBackupFolder`, `listBackups`, restore's `verifyBackupForRestore` and `createBackup`'s read-back all use it;
   restore.cpp's private `readManifest` and backup.cpp's `readSmallFile` for manifests go.
3. **Leave out history**: before the copy, the live song's summary without history gives an estimate with full-width
   hash and size; over the limit → `ws.backup.manifest` with no folder. After the copy: the manifest with history; if
   over the limit, without history (`BackupInfo::historyLeftOut = true`); still over → `ws.backup.manifest`, staging
   removed. Then the read-back from staging (with the request's limit) must equal the written manifest before publishing.
   `BackupRequest::manifestLimit` (test only, default 64 MiB) and `BackupRequest::faultForTest` (test only: called at
   named steps; a returned error is reported as that step's failure) exist for the tests.
4. **Scheduler** (backup_schedule.cpp): a failed scheduled `tick` sets `retryNotBefore_ = now + 1 h`; `refresh` takes the
   next due time as the latest of the interval rule, `retryNotBefore_`, and, for unreadable folders whose name parses as a
   backup time T newer than the newest readable scheduled backup, T + 1 h. A success clears `retryNotBefore_`.
   `planRotation`'s space rule sums only readable backups' bytes. `BackupStatus` gains `invalidBytes` and
   `lastHistoryLeftOut`; `describeBackupStatus` names the unreadable folders' size and the left-out note.
5. **CLI** (src/cli_ws/ws_cli.cpp `cmdBackup`): one more text line `history description left out: too large` and the JSON
   field `historyLeftOut` when it happened.

## Technical Context

**Language/Version**: C++20; mg_core (src/workspace) stays Qt-free; the CLI line in mg_ws_cli
**Primary Dependencies**: none new; `mg::Json` (json.h) limits
**Storage**: backup folders (`backup.sqlite`, `manifest.json`), staging folders `.staging-<name>`
**Testing**: new program `mg4084_backup_manifest` in the mg_qt_tests runner (tests/workspace_qt/mg4084_backup_manifest.cpp),
cases ac01, ac01b, ac01c_clock, ac01c_space, ac02, staging_kill, disk_full; CTest names `backlog.mg4084.<case>`; existing
backup, restore, archive and schedule tests unchanged
**Target Platform**: Windows (record), Linux, macOS
**Project Type**: desktop studio, storage layer
**Performance Goals**: one extra manifest serialisation without history only when the first is over the limit; one extra
read of the manifest per backup (the read-back); the live-summary estimate reads the inventory, not the history
**Constraints**: Qt-free core; offline; no change for backups whose manifest is under 64 MiB except the read-back
**Scale/Scope**: 4 source files, 2 headers, 1 CLI file, 1 new test program, registration

## Constitution Check

- I. Native toolchains: C++/CMake only. Pass.
- II. Local-first, deterministic core: mg_core gains no Qt and no network; the scheduler stays timer-free. Pass.
- III. Modular engines: changes stay behind the existing backup API; additions are optional request fields. Pass.
- V. Proportionate verification: each acceptance sentence has a test and a plant that turns it red, logs kept in
  MidiGenesis-tmp/spec-handover/mg-4084/. Pass.
- VI. Honest claims: the 64 MiB crossing point is computed, not measured; tests use a small test limit and a padded
  manifest, stated in the spec's assumptions. Pass.
- Studio 2.0 durable composition: no good copy is deleted for an unreadable one; a backup counts as made only after it
  reads back. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4084-mg-4084-backup-manifest-too-large/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/backup-manifest-limits.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/backup.h           # limits, readBackupManifest, request/info fields
include/midigenesis/workspace/backup_schedule.h  # retry wait, status fields
src/workspace/backup.cpp                         # write decision, read-back, one reading step
src/workspace/backup_schedule.cpp                # due time, space rule, status sentence
src/workspace/restore.cpp                        # uses readBackupManifest
src/cli_ws/ws_cli.cpp                            # CLI line / JSON field
tests/workspace_qt/mg4084_backup_manifest.cpp    # new test program
tests/qt/CMakeLists.txt                          # registration
```

**Structure Decision**: the existing workspace library and the mg_qt_tests runner; no new library.

## Complexity Tracking

None.
