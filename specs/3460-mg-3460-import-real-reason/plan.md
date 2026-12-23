# Implementation Plan: Import messages give the real reason (MG-3460)

**Branch**: `feat/mg-3437-3462-cli-messages` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

In `MainWindow::importMidiFile` (src/gui/mainwindow.cpp), when the lenient open also refuses a file, tell apart a file
that does not start with the `MThd` signature (keep "is not a standard MIDI file", `import.not_midi`) from a MIDI file the
reader refuses (new text "was refused by the MIDI reader: <code>: <text>", code `import.refused`). Add one slot to the
existing studio test `test_import_damaged` and one CTest name.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI only; mg_core untouched)
**Primary Dependencies**: midi::openSong (existing)
**Storage**: N/A
**Testing**: `mg_studio_tests test_import_damaged refusalGivesTheReadersReason` registered as
`backlog.mg_3460.import_message_gives_real_reason`; existing `backlog.mg_1604.*` and the develop-idea test stay green
**Target Platform**: Windows x64 of record (offscreen Qt in tests)
**Constraints**: the message names only the file (no folder), as today; the song is unchanged
**Scale/Scope**: ~10 lines of product code, one test slot

## Constitution Check

- I/II: no core change; Qt stays out of mg_core. PASS
- IV MIDI correctness: no reader change; only the message. PASS
- V Verification: targeted GUI test with two refused fixtures and one non-MIDI fixture. PASS
- VI Honest messages: the real reason replaces a wrong one. PASS

## Project Structure

```text
src/gui/mainwindow.cpp          # importMidiFile refusal branch
src/gui/mainwindow.h            # comment listing import codes (+ import.refused)
tests/gui/test_import_damaged.cpp
tests/qt/CMakeLists.txt         # one add_test line
```

## Complexity Tracking

None.
