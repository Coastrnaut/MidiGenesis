# Implementation Plan: An export split by port never replaces a file without saying so

**Branch**: `feat/mg-4754-4755-no-overwrite` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

A small Qt-free helper compares output names with input names and writes a set of files together. The command line and the studio
use it for the port files of a planned MIDI export. The studio asks once about all existing port files. MG-4755 and MG-4759 use
the same helper.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the studio question only

**Primary Dependencies**: `isSameFile` (include/midigenesis/core/paths.h:137), `writeTextAtomic` (src/core/project.cpp:116),
`platform::replaceFile` (src/platform/platform.cpp:279), `exportMidiPlanned` (src/export/export_planned.cpp:45)

**Storage**: files the person names; working files `.mg-<process>-<number>.new` and `.old` beside each target, removed at the end

**Testing**: CTest: a core check, a CMake script over the real `midigenesis`, an offscreen Qt test

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop app and command line over one core library

**Performance Goals**: none new; up to 32 files, compared pairwise

**Constraints**: mg_core stays Qt-free and network-free; output bytes, names and standard output of a successful export unchanged

**Scale/Scope**: one new core file pair, two callers, three tests

## Constitution Check

- Qt-free core: the helper is in src/core and uses std::filesystem only. Pass.
- No network, provider, consent or privacy path is touched. Pass.
- Tests are written with the code and each is proven by a planted fault. Pass.
- Windows output bytes unchanged. Pass.

## Design

1. `include/midigenesis/core/output_files.h` and `src/core/output_files.cpp`: `outputClash`, `existingFiles`, `writeFilesTogether`
   ([contract](contracts/output-files.md)).
2. `src/cli/main.cpp` `cmdExportPlanned`: after the plan is made and before the first write, `outputClash` over the planned files
   (and the routing file when it would be written) against the input and the routing file; exit 2. Existing port files are listed
   on standard error after the write, only when more than one port is used. The routing file and the MIDI files are one set.
3. `src/gui/mainwindow.cpp` `exportPlannedMidiTo`: names other than the chosen one that exist go into one Yes/No question, default
   No. Then the set is written together. After a failure the status bar shows the sentence of the set writer, because the general
   sentences for these codes say that nothing was changed.

## New wording for the owner

| Where | Text |
|---|---|
| command line, exit 2 | `error: the file for port 1 names the input file: song-port1.mid; nothing was written` |
| command line, exit 2 | `error: the file for port 1 names the --routing file: song-port1.mid; nothing was written` |
| command line, standard error | `replaced: song-port2.mid (it existed before this export)` |
| both, after a failed write | `...; no file was changed` |
| both, when putting back fails | `...; new: A; as before: B; the earlier content of A is kept in C` |
| studio question, title | `Replace files` |
| studio question | `These files already exist in FOLDER and would be replaced:` + one name per line + `Replace them?` |
| studio, after a failed export | `The export did not finish: ` + the sentence above |
| studio, all files in place but not confirmed by the disk | `The files are written, but: ` + the reason |

The studio's "Export cancelled; nothing was written." is existing wording.

## Project Structure

```text
include/midigenesis/core/output_files.h    # new
src/core/output_files.cpp                  # new
src/cli/main.cpp                           # cmdExportPlanned
src/gui/mainwindow.cpp                     # exportPlannedMidiTo
tests/core/util/output_files_check.cpp     # helper, with injected failures
tests/cli/export_ports_keep.cmake          # real binary
tests/gui/test_planned_midi_export.cpp     # question and "no"
docs/cli/README.md                         # existing-files paragraph
```

## Complexity Tracking

None.
