# Implementation Plan: A failed second output puts the first one back

**Branch**: `feat/mg-4846-second-file-puts-first-back` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`chart-import`, `midi-export` of a chart, `recipes compose` and `preview` build all their files first and hand them to
`writeFilesTogether` (MG-4754) in one call. A small text function adds the names of all files to the message "no file was changed".

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `writeFilesTogether` (include/midigenesis/core/output_files.h, MG-4754)

**Storage**: the output files of the four commands

**Testing**: CTest, one CMake script over the real `midigenesis`, registered once for each command

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line over a core library

**Performance Goals**: none new; each file is still written once, and an older earlier file is copied once

**Constraints**: bytes, standard output and exit codes of a successful run unchanged; no working file left

**Scale/Scope**: four commands, two source files, one shared writer

## Constitution Check

- Atomic, validated writes (Studio 2.0 section): strengthened, several files now change together. Pass.
- Qt-free core, no network, no provider. Pass.
- Tests with planted faults, one for each command. Pass.

Checked again after the design: no change.

## Design

1. `src/core/output_files.cpp` `withFileNames(message, files)`: adds the names in brackets when the message ends with "no file was
   changed". For a write the disk did not confirm it adds
   "all files are new" with the names. Any other message already names the state of each file.
2. `src/cli/main.cpp` `cmdChartImport`: chart, then report. Exit 6.
3. `src/cli/main.cpp` `cmdChartMidiExport`: MIDI file, then occurrence file. Exit 6.
4. `src/cli/main.cpp` `cmdPreview`: manifest, MIDI file, fit report; the lines about the files are printed after the write. With no output
   file nothing is called. `writeFitReport` has no caller left and goes. Exit 3.
5. `src/cli/recipes_cli.cpp` `cmdCompose`: MIDI file, then manifest; "wrote", "manifest" and the MIDI report come after the write. Exit 3.

## New wording for the owner

| Where | Text |
|---|---|
| exit 6 or 3 | `error: cannot write 'report.json': a folder has that name; no file was changed (song.mgchart, report.json)` |
| exit 6 or 3, not confirmed by the disk | `error: 'report.json' was REASON; all files are new (song.mgchart, report.json)` |
| exit 6 or 3, putting back failed | `error: cannot write 'report.json': REASON; new: song.mgchart; as before: report.json; the earlier content of song.mgchart is kept in PATH` |

## Project Structure

```text
include/midigenesis/core/output_files.h  src/core/output_files.cpp
src/cli/main.cpp  src/cli/recipes_cli.cpp
tests/cli/second_file_first_back.cmake   # new, real binary, ROUTE = one of the four
tests/cli/CMakeLists.txt  tests/core/util/output_files_check.cpp
docs/cli/README.md
```

## Complexity Tracking

None.
