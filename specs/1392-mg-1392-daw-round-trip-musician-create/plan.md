# Implementation Plan: From MidiGenesis to a DAW and back as a new version

**Branch**: `feat/b1000-io-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Back: a core function turns a MIDI file into a new version of an existing song through the workspace service, and
`midigenesis_ws reimport` calls it. Out: the owner's REAPER script learns to prepare an export folder by itself, and the schema 2
test gains a case that exports a small song and compares it with a hand-written report.

## Technical Context

**Language/Version**: C++20; CMake script mode 3.25; the existing Lua script is not changed

**Primary Dependencies**: none new

**Storage**: song workspace (no schema change; author, reason and scope fields exist); run folder `inputs/`, `reports/`, `jobs.tsv`

**Testing**: CTest `ws.import.daw_reimport_provenance` (new) and `daw.reaper_schema2_exact` (extended), both written, not run

**Target Platform**: all; the REAPER run itself is an owner step

**Project Type**: desktop application with command lines

**Performance Goals**: none

**Constraints**: no build or test starts REAPER; the import into a new song keeps its output; only the service writes versions

**Scale/Scope**: one core function, one subcommand, two script options, one fixture song

## Constitution Check

- I: the import is core code without Qt; the subcommand sits in the workspace command line. Pass.
- II: no network. Two runs on equal input give equal content; only ids and times differ, as for every version. Pass.
- III: all writes go through the one workspace service; it checks locks and the base version. Pass.
- IV: files are read with the existing reader, which reports what it cannot carry. Pass.
- V: tests come first in the task order; running them is left to the final test run. Pass.
- VI (honest results): preparing is never reported as an import; the hand-written report says so in its own text. Pass.
- VII (privacy, provenance): only the file name and its SHA-256 are stored. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/workspace/midi_reimport.h, src/workspace/midi_reimport.cpp   # reimportMidi
include/midigenesis/workspace/service.h, src/workspace/service.cpp              # author "import"
src/orchestration/provenance_badges.cpp                                         # the badge of that author
src/cli_ws/ws_cli.cpp                                                           # subcommand reimport
cmake/owner/reaper_import.cmake                                                 # EXPORT_DIR, PREPARE_ONLY
tests/core_standalone/workspace_midi_reimport_check.cpp, tests/workspace_import.cmake
tests/daw/ReaperSchema2Exact.cmake, tests/daw/fixtures/fresh_export/            # fresh export case
docs/cli/README.md, docs/lab/reference/guides/daw-compatibility.md
```

**Structure Decision**: the import function stands beside `legacy_import`; the owner script keeps its place.

## Complexity Tracking

No violation.
