# Implementation Plan: The studio's production MIDI export equals `midi-export`, report included

**Branch**: `feat/w1-g021-export` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1517-mg-1517-exported-midi-or-package-musician-create-part-1-of-2/spec.md`

## Summary

The guided export (MG-524) already writes its MIDI files through `exportProductionMidi`, the function `midi-export` calls, but it
throws away the MG-830 export report of the song file. The result gains that report and the name of the song file; one shared
function gives the report lines that `printMidiExportReport` prints, the command keeps printing them and the dialog shows them
in its status text. A CTest script exports one song both ways (the core assistant through a test program, the real
`midigenesis midi-export`) and compares the file trees by SHA-256 and the report lines.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang), CMake 3.25 scripts for the test

**Primary Dependencies**: mg_core (`exporter::runAssistantExport`, `exportProductionMidi`, `midiExportReportLines`); Qt 6 Widgets only in
the dialog (src/gui)

**Storage**: files in the chosen folder; nothing new

**Testing**: CTest `backlog.cap_0172.ac01_studio_export_production_midi` (CMake script + `mg_core_tests export_guard_check`);
the existing export assistant tests stay unchanged

**Target Platform**: Windows x64 (record), Linux and macOS development

**Project Type**: desktop app + CLI over a Qt-free core

**Performance Goals**: none new (one more vector copy per export)

**Constraints**: mg_core stays Qt-free; the files written by both paths are unchanged byte for byte; offline

**Scale/Scope**: 2 core files, 1 GUI file, 1 CLI call site, 1 test program mode, 1 test script

## Constitution Check

- I Native toolchains: no new dependency. PASS
- II Offline deterministic core: core change is a returned value only; outputs unchanged. PASS
- III Modular engines: report built in mg_core, shown by the GUI. PASS
- IV Verified MIDI correctness: the test compares the bytes of both exports. PASS
- V Proportionate verification: one focused test plus the existing export tests of the touched area. PASS
- VI/VII: no claims, no data. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1517-mg-1517-exported-midi-or-package-musician-create-part-1-of-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/report-lines.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/export/export_assistant.h   AssistantResult: songFile, midiReport
include/midigenesis/export/package.h            midiExportReportText(target, report)
src/export/export_assistant.cpp                 keeps the production report
src/export/package.cpp                          printMidiExportReport uses midiExportReportText
src/gui/export_assistant_dialog.cpp             shows the lines in the status text
tests/core_standalone/export_guard_check.cpp    mode studio_production
tests/cli/export_studio_production.cmake        the comparison
tests/cli/CMakeLists.txt                        registers the test (needs the midigenesis target)
```

**Structure Decision**: existing modules; no new library or target.

## Complexity Tracking

None.
