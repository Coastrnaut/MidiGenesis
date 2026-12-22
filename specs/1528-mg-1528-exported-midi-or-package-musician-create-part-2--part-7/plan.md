# Implementation Plan: Guided export on the command line (MG-1528)

**Branch**: `feat/r7-g092-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free list of the guided export questions beside the assistant export (MG-524), a legacy CLI command
`midigenesis export-guided FILE --dir DIR` that asks them on standard output and reads the answers from standard
input, and a studio test that compares the dialog's check boxes with the list and the two routes' written files.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets `agent-ninja-release`
**Primary Dependencies**: mg_core (export assistant, project load), the legacy CLI (`src/cli/main.cpp`), Qt 6 Widgets
for the studio test only
**Storage**: files in the chosen folder only
**Testing**: CTest; the studio test is a `tests/gui` program in `mg_studio_tests` (offscreen) that also starts the CLI
**Target Platform**: Windows x64 (primary), Linux/macOS dev
**Project Type**: desktop app + CLI
**Constraints**: mg_core stays Qt-free; offline; no change to exported bytes, the dialog, or existing commands
**Scale/Scope**: one new header function, one CLI command, one test

## Constitution Check

- Principle I (platforms): no platform-specific code. PASS
- Qt-free core: the question list lives in mg_core (`export_assistant.h`), no Qt. PASS
- Offline default: the command calls no provider; it opens no audio device. PASS
- Song unchanged / export bytes unchanged: the command writes through `runAssistantExport`, unchanged. PASS
- Spec Kit: full workflow for MG-1528. PASS

## Project Structure

```text
include/midigenesis/export/export_assistant.h   + AssistantQuestion, assistantQuestions(), setAssistantAnswer()
src/export/export_assistant.cpp                  + the list (texts equal the dialog's labels without '&')
src/cli/main.cpp                                 + export-guided command (option table, usage, dispatch)
docs/cli/README.md                               + export-guided paragraph
tests/gui/test_cli_guided_export.cpp             new: backlog.cap_0173.ac07_cli_guided_export_matches_studio
tests/qt/CMakeLists.txt                          + MG_CLI_EXE for the new test, test name registration
tests/cli/studio/audit/coverage-map.json         + "midigenesis export-guided": "studio:export"
generated catalogues (cmake/regen_generated.cmake), interface index
```

The dialog source (`src/gui/export_assistant_dialog.cpp`) is not changed: the test reads its check boxes by object
name (`exportSongMidi` ... `exportSectionClips`) and compares text (without '&'), default and order with the list.

## Complexity Tracking

None.
