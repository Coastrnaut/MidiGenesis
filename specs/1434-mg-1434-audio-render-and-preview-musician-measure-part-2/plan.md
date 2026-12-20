# Implementation Plan: An armed track finds its MIDI input again after a replug (MG-1434)

**Branch**: `feat/g-audio-render` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`MidiInputService` (src/qt/midi_devices.cpp) gains an opt-in "reconnect same name" mode: while enabled and the chosen device is Lost, the 2 s
presence timer keeps running and `checkPresence` reopens the device when exactly the chosen (disambiguated) name is listed again; nothing else is
ever opened. It also measures input latency per message (service clock at handling minus the driver timestamp, clamped at 0), keeping the last 32
samples for the chosen name across reconnects and reporting the median. `MidiRecorder` (src/gui/midi_recorder.cpp) enables the mode while a
track is armed and disables it on disarm, and on a Lost → Connected change while armed sets its status to name the device, the armed track and the
measured latency. MainWindow already shows recorder status; it is not edited.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Core/Widgets (service and gui layers); no new dependency

**Storage**: N/A

**Testing**: QtTest `test_midi_input_reconnect` (tests/gui, globbed into mg_studio_tests) through `MainWindow` with `MockMidiInputPort`;
CTest alias `gui.midi_input.reconnect_same_name`; existing `test_midi_input` and `test_midi_recording` must pass unchanged.

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop app

**Performance Goals**: reconnect within one presence interval (2 s) of the device being listed again

**Constraints**: MG-521 "explicit choice only" stays the default; no mainwindow edit; mock port only

**Scale/Scope**: two services touched, one test file, one CTest alias

## Constitution Check

- I/II: Qt service and gui only; mg_core untouched. PASS
- III Safe integrations: a device opens only on an explicit choice or, while armed, as the very device the musician chose; never another. PASS
- V/VI: mock evidence; no hardware claim; latency is labelled "measured" from the driver timestamps. PASS
- Studio 2.0 human control: the arm is the musician's explicit choice; reconnect never starts a take. PASS

Post-design: PASS.

## Project Structure

```text
include/midigenesis/qt/midi_devices.h   # setReconnectSameName, reconnectSameName, reconnects, inputLatencyMs, latencySamples, setClock, latencyText
src/qt/midi_devices.cpp
src/gui/midi_recorder.h / .cpp          # enable while armed; status on reconnect
tests/gui/test_midi_input_reconnect.cpp
tests/qt/CMakeLists.txt                 # CTest alias gui.midi_input.reconnect_same_name
```

**Structure Decision**: keep device logic in the input service; the recorder owns the "armed" condition.

## Complexity Tracking

None.
