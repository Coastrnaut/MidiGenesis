# Implementation Plan: Role-to-instrument routing dictionary at MIDI export (MG-2205)

**Branch**: `feat/g-sound-routing` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

What already works (named tests): the planned MIDI export puts every lane on a port and channel and keeps track programs
(`cli.export_planned*`, MG-3591 tests); MusicXML writes part names. Missing: a role-to-instrument file. This plan adds a
Qt-free routing module in `mg_core` (make, read, check, apply), and `export FILE --out OUT.mid --routing R.json` in the
`midigenesis` command line. The planned export itself is unchanged, so exports without `--routing` keep their bytes.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free) and the `midigenesis` CLI
**Primary Dependencies**: core Json, `exporter::exportMidiPlanned`, `gmProgramName`, `roleName`/`roleFromName`
**Storage**: one JSON file named by the musician (`mg.routing`, version 1), at most 256 KiB
**Testing**: `mg_core_tests` case `routing_dictionary` and the CLI test `backlog.cap_0564.ac01_role_to_instrument_routing_dictionary`
(cmake -P driver running the real `midigenesis` on a generated song in a temporary folder)
**Target Platform**: Windows, Linux, macOS
**Project Type**: library plus command line
**Constraints**: byte-identical export without the option; nothing written on a refusal; the song is not changed
**Scale/Scope**: new routing.h/.cpp, main.cpp option, docs/cli/README.md row, tests

## Constitution Check

- Qt-free core: the module is in `src/export` (mg_core) with no Qt include. PASS
- Offline: reads and writes local files only. PASS
- Preserve fixture hashes: no golden changes when the option is absent (FR-003, checked by the test). PASS
- New public contract (CLI option, file schema): has MG-2205; interface index regenerated. PASS

## Project Structure

```text
include/midigenesis/export/routing.h
src/export/routing.cpp
src/cli/main.cpp                       # --routing on export --out
docs/cli/README.md                     # the option
tests/core/test_routing_dictionary.cpp (or the existing export test file)
tests/cli/routing/routing_dictionary.cmake + CMake registration
```

## Complexity Tracking

None.
