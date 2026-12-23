# Implementation Plan: Archive cross-machine round trip with the schema version checked

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only feature. Product behaviour is already on main (archive.cpp:143 writes `schemaVersion`, :183-185 refuses a
manifest without it, archive_import.cpp:158 refuses an out-of-range version). Add two slots to
`tests/workspace_qt/test_workspace_archive_import.cpp`:

- `crossMachineRoundtrip`: from the fixture song (`initTestCase`, which already builds a song and its archive) add an
  alternative branch with one edit, export a fresh archive, copy only the archive into a new `QTemporaryDir` tree,
  delete the source song folder copy used for this slot, import, and compare each branch head's recorded content hash
  with the source's (read before deletion) and the imported song's schema version with the manifest's.
- `missingSchemaVersionRefused`: rebuild the archive with the top manifest's `schemaVersion` removed (then 0), all
  entry fingerprints consistent (the `newerSchemaRefused` rebuild pattern, test file :201-240), import → refused
  (`ws.archive.manifest`), target absent.

Register `add_test(NAME workspace.archive_cross_machine_roundtrip COMMAND mg_qt_tests test_workspace_archive_import
crossMachineRoundtrip missingSchemaVersionRefused)` in `tests/workspace_saving.cmake` with the ENVIRONMENT of the
`mg_add_qtest` test and RUN_SERIAL (as the parent test).

## Technical Context

**Language/Version**: C++20, QtTest
**Primary Dependencies**: MG-353/354 archive export/import; SQLite store
**Storage**: temporary folders only
**Testing**: the slots above; reruns `^test_workspace_archive_import$|^core\.workspace_archive_import_standalone$|^test_fault_archive_portability$`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: test only
**Performance Goals**: under 60 s
**Constraints**: no product change unless a fault is found (then a scoped fix with a note in tasks.md)
**Scale/Scope**: about 1 h

## Constitution Check

- Qt-free core untouched; Qt only in the test. PASS
- Stored songs replay unchanged: nothing in the product changes. PASS
- Offline: no network. PASS

## Project Structure

```text
specs/1832-mg-1832-song-workspace-operator-guard/  plan.md, research.md, data-model.md, quickstart.md, contracts/, tasks.md
tests/workspace_qt/test_workspace_archive_import.cpp   two new slots
tests/workspace_saving.cmake                           one add_test
```

## Complexity Tracking

None.
