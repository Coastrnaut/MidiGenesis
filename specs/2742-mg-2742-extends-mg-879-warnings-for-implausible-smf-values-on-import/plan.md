# Implementation Plan: MG-2742 import warnings on legacy commands, tolerated missing End Of Track, assumed defaults

**Branch**: `feat/r7-g092-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three warning-only additions around the one SMF import. (1) The shared song loader of the legacy `midigenesis` commands
gets an optional warnings stream; `loadAny` passes standard error, so render, analyze and the others print the import
warnings as `validate` does. (2) A read limit `acceptMissingEot` (off by default) lets readSmf keep a fully read track
chunk without End Of Track and list it on the file; the import turns each into `import.missing_eot`. (3) An open-song
option makes openSong add one open note `import.defaults_assumed` naming the tempo, meter and key absent at tick 0.
Only `midigenesis_ws import` turns options (2) and (3) on, so every other reader, every golden and every stored song is
unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, warnings as errors), CMake 3.25 scripts for the CLI checks
**Primary Dependencies**: mg_core (midi, analysis), midigenesis and midigenesis_ws executables; no Qt in the core
**Storage**: none (planted files written by the test into its build folder)
**Testing**: CTest `backlog.r8_469.ac01..ac03`: driver `tests/core_standalone/mg2742_import_warnings_check.cpp` (writes
the planted files and checks the core rules) and `tests/cli/mg2742/import_warnings.cmake` (runs the CLIs)
**Target Platform**: Windows x64 (Linux/macOS build the same code)
**Project Type**: library plus CLIs
**Performance Goals**: one scan of the tick-0 events per import; nothing per note
**Constraints**: stdout and written files of the legacy commands byte-identical; strict readers refuse as before;
imported songs unchanged; export.smf_contract refusal list unchanged
**Scale/Scope**: 3 warnings, 3 tests, 5 planted files

## Constitution Check

- I/II Qt-free core, offline: core changes in src/midi and src/analysis only; no provider, no network. PASS
- Preserve fixture hashes: no export change; strict reader default unchanged; warnings are text only. PASS
- Spec Kit workflow: this folder, every step through its skill. PASS
- Tooling C++/CMake only: driver in C++, CLI check in a CMake script. PASS

## Project Structure

```text
include/midigenesis/midi/smf.h          ReadLimits::acceptMissingEot, SmfFile::tracksWithoutEot, code comment
src/midi/smf.cpp                        readSmf keeps the chunk; smfToComposition reports import.missing_eot
include/midigenesis/midi/song_open.h    OpenOptions::acceptMissingEot, ::noteDefaults, kDefaultsAssumed
src/midi/song_open.cpp                  openSong passes the limit and adds the open note
include/midigenesis/analysis/metrics_batch.h, src/analysis/metrics_batch.cpp   optional warnings stream
src/cli/main.cpp                        loadAny passes std::cerr as the warnings stream
src/cli_ws/ws_cli.cpp                   import turns both options on
docs/cli/README.md                      the three codes
tests/core_standalone/mg2742_import_warnings_check.cpp, tests/core/CMakeLists.txt
tests/cli/mg2742/import_warnings.cmake, tests/cli/CMakeLists.txt
```

**Structure Decision**: the warnings are made where the facts are known (reader, import, open), printed by the existing
surfaces; the turn-on is an option so that no other reader changes.

## Complexity Tracking

None.

## Post-design Constitution Check

Re-checked after research.md, data-model.md and the contract: PASS on every row.
