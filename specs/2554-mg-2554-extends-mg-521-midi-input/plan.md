# Implementation Plan: Check MIDI loopback (MG-2554)

**Branch**: `feat/g-transport` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2554-mg-2554-extends-mg-521-midi-input/spec.md`

## Summary

A Qt-free core (`midi::loopback`) defines the test notes, matches arrivals to sends and writes the report. A Qt
service object (`qt::MidiLoopbackCheck`) drives one check with the existing MG-521 input service and MG-523 output
service: it refuses unsafe starts, sends the notes on a timer through a new `MidiOutputService::sendNow`, collects the
input's messages, waits a settle time, ends with the output's safe reset and emits the report. The MIDI devices dialog
gets a "Check loopback" button and a report label.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI and Qt service only)
**Primary Dependencies**: mg_core midi (new loopback_check), mg_qt midi_devices (input/output services), mg_gui dialog
**Storage**: none
**Testing**: `tests/unit/test_midi_loopback_report.cpp` (core logic), `tests/qt/test_midi_loopback_check.cpp` (mock ports,
offscreen), aliases `backlog.r8_281.ac01..ac03`; both run in mg_qt_tests (no core-preset rows needed)
**Target Platform**: Windows x64 of record; Linux/macOS dev (mock ports only in tests)
**Project Type**: desktop app over a Qt-free core
**Performance Goals**: a 256-note check ends within N x spacing + settle (< 3.2 s)
**Constraints**: mg_core stays Qt-free; no device opened by the check; no song touched; no real device in tests
**Scale/Scope**: ~250 lines of code, 2 test files

## Constitution Check

- I Native toolchains: none added. Pass.
- II Offline deterministic core: matching is pure; timing only in the Qt layer. Pass.
- III Modular: new core unit + Qt object; existing services gain one method. Pass.
- IV MIDI correctness: note-on/note-off pairs on channel 16, safe reset at the end. Pass.
- V Proportionate verification: mocks, offline. Pass.
- VI Honest claims: mock evidence only; no claim about real hardware latency. Pass.
- VII Privacy/offline: local MIDI only. Pass.

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/midi/loopback_check.h, src/midi/loopback_check.cpp         core (Qt-free)
include/midigenesis/qt/midi_loopback_check.h, src/qt/midi_loopback_check.cpp    Qt driver
include/midigenesis/qt/midi_devices.h, src/qt/midi_devices.cpp                  sendNow; mock send observer
src/gui/midi_devices_dialog.h/.cpp                                              button + report label
src/gui/mainwindow.cpp (midiDevicesDialog(), one additive line)               recording-active predicate
tests/unit/test_midi_loopback_report.cpp, tests/qt/test_midi_loopback_check.cpp, tests/qt/CMakeLists.txt
docs/guides/ (the MIDI devices section)                                         one paragraph
```

**Structure Decision**: the logic lives in the core so it is testable without devices; the Qt object only schedules.

## Complexity Tracking

None.
