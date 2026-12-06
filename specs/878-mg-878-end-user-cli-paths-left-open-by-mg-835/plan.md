# Implementation Plan: End-user CLI paths left open by MG-835

**Branch**: `feat/mg-740-886-replay-cli-fixes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Three small CLI fixes with tests. (1) `midigenesis_ws` write commands other than `create`/`import` check that the
folder holds a workspace before the writable open (which creates the lock and database), reusing the read commands'
`ws.cli.not_found` / `ws.cli.not_workspace` refusals (exit 3). (2) `midigenesis midi-export` maps a read failure with an
`io.*` code to exit 3, as `cmdExport` already does at line 275; the MG-835 pin moves from 4 to 3 with a change note.
(3) `LegacyRead` gains `sourceVersion`; `midigenesis_ws import` prints one migration line and a JSON `migration` object.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake script tests
**Primary Dependencies**: none new
**Storage**: workspace SQLite store (unchanged)
**Testing**: CTest `cmake -P` drivers against the built `midigenesis` and `midigenesis_ws`
**Target Platform**: Windows x64
**Project Type**: CLI
**Constraints**: mg_core stays Qt-free (legacy_import.h/.cpp are core; the change adds one string field); offline
**Scale/Scope**: 3 source files, 2 new test drivers, 1 test pin change, docs

## Constitution Check

- Qt-free core: only a `std::string` field in core; PASS.
- Offline default, no provider: PASS (no network path touched).
- Transactional changes / no competing scores: the refusal happens before any store is opened; PASS.
- Exit codes are product-facing and documented: docs/cli/README.md updated with change notes; PASS.
- Tests named and anchored (SC-004); PASS.

## Design

| Piece | File | Change |
|---|---|---|
| Existing-workspace guard | src/cli_ws/ws_cli.cpp | `openExistingForWrite(dir)`: the `openReadOnly` path checks (not a directory -> `ws.cli.not_found`; no `workspace.sqlite` -> `ws.cli.not_workspace`) then `openForWrite`. Used by compose, the album write session, merge/promote and command. `create` and `import` keep `openForWrite`. |
| midi-export exit | src/cli/main.cpp (cmdMidiExport) | `fail(c.error().code.rfind("io.", 0) == 0 ? 3 : 4, ...)` |
| Source version | include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp | `std::string sourceVersion;` mgproj: header `formatVersion`; midi: `smf format N`; mgl and journal: empty (not recorded). |
| Migration note | src/cli_ws/ws_cli.cpp (cmdImport output) | text line and JSON `migration` (contract) |
| Pin | tests/r6/end_user_paths/exit_codes.cmake | `midi_export_missing_input` 4 -> 3, comment replaced by a change note |
| Tests | tests/cli/ws_paths/compose_empty_folder.cmake, migration_note.cmake | registered in tests/cli/CMakeLists.txt as `cli.r6_compose_empty_folder`, `cli.r6_migration_note` |
| Docs | docs/cli/README.md | compose needs `create` first; midi-export missing input exit 3; import migration note |

## Known issues

- The MG-835 comment in exit_codes.cmake records the 4; it is replaced, not kept, with the change note naming MG-878.
- Command catalog and action audit: no command, option or code is added, so regeneration is run and expected to be
  unchanged (checked in the polish task).

## Project Structure

Documentation: this directory (spec, plan, research, data-model, contracts/cli-paths.md, quickstart, tasks).
Source: the files in the Design table only.
