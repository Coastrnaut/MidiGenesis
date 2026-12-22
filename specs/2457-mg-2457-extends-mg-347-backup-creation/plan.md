# Implementation Plan: Backup and restore prove the restored song is the same song (MG-2457)

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2457-mg-2457-extends-mg-347-backup-creation/spec.md`

## Summary

This is a test-only addition to MG-347. One SQLite test program, `tests/workspace_qt/mg2457_backup_restore.cpp`, runs
in `mg_qt_tests` with three cases, registered as `backlog.r8_184.ac03`, `backlog.r8_184.ac04` and `backlog.r8_184.ac05`.
It drives the existing backup (MG-347), restore (MG-349) and named version (MG-380) behaviour on real workspace files
and compares the restored song with the original part by part. No product gap is expected. If the implementation finds
one, it is named here and fixed in the Qt-free core.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja preset `windows-msvc-ninja`)

**Primary Dependencies**: `mg_core` (workspace service, backup, restore), `mg_workspace_qt` (SQLite store and
`sqliteStoreOpener()`), Qt6::Core (QCoreApplication, QTemporaryDir)

**Storage**: SQLite workspace files in a temporary folder. Backups go under `<tmp>/backups`, restores into new folders.

**Testing**: CTest through the multi-call runner `mg_qt_tests`, offscreen environment, timeout 300 s

**Target Platform**: Windows x64 (also builds on Linux and macOS)

**Project Type**: library tests

**Performance Goals**: each case finishes in under 30 s

**Constraints**: offline, no provider. Fixed ids and clock, so twin workspaces match. No schema change, no goldens
changed. Restore never writes the backup or the original.

**Scale/Scope**: about 10 versions, 2 branches, 2 tracks, 2 suggestions per workspace

## Constitution Check

- **II. Local-first, offline, deterministic core**: pass. Test only, offline, fixed ids and clock. The Qt-free core is
  untouched.
- **V. Proportionate, honest verification**: pass. Each case carries a planted twin or a damaged file that has to be
  caught, so no comparison can pass without checking anything.
- **VII. Provenance, privacy and licence**: pass. The default backup leaves out raw transcripts, and the fixture holds no
  transcripts or credentials.
- **Studio 2.0 durable composition**: pass. The Song Workspace Service is the only durable store, and every write goes
  through it or through the store writer used by existing fixtures.

Re-check after design: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2457-mg-2457-extends-mg-347-backup-creation/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/backup-restore-check.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/workspace_qt/mg2457_backup_restore.cpp   # new: cases ac03, ac04, ac05
tests/qt/CMakeLists.txt                          # registration beside the MG-2447 block
```

**Structure Decision**: one new test program, no product file changes.

## Complexity Tracking

No violations.
