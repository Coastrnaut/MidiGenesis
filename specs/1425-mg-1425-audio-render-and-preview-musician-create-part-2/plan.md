# Implementation Plan: Loop playback that takes changes at the next pass (MG-1425)

**Branch**: `feat/g-audio-render` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Two transports gain loop behaviour. (1) Preview: `PcmSource` holds an optional queued PCM block and swaps it in exactly when a looping read wraps
from the loop end to the loop start; `TransportService::queueAtNextLoopStart` renders (or takes from the render cache) the changed version and
queues it, and remembers its content key so the next claim of that key does not re-render. (2) External MIDI: a Qt-free
`midi::output::scheduleLoopPass(c, start, end)` builds one pass (program changes at 0, controls and notes that start in the region, note-offs
clipped to the loop end, times relative to the loop start); `MidiOutputService::playLoop` plays passes back to back on the output clock, sends
note-offs for anything still sounding at the wrap, swaps in a composition queued by `queueLoopChange`, and keeps the existing safe reset on stop.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang)

**Primary Dependencies**: Qt 6 Core/Multimedia (service layer), mg_core (`midi/output_schedule`, Qt-free)

**Storage**: N/A

**Testing**: QtTest `test_loop_transport` (tests/qt, globbed into mg_qt_tests) with `TransportService(useDevice=false)` reading the
`PcmSource` directly, and `MockMidiOutputPort` + `MidiOutputService::setClock`/`pump`. CTest names `gui.transport.swap_at_next_loop_start` and
`gui.transport.external_midi_loop`.

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop app with Qt-free core

**Performance Goals**: pass starts on the output clock with 0 ms accumulated drift (pass k at start + k x loop length)

**Constraints**: no device in tests; mg_core stays Qt-free; no renderer/export edits; mainwindow untouched (services only)

**Scale/Scope**: one core function, two service additions, one test file, two CTest aliases

## Constitution Check

- I Native toolchains: portable C++ only. PASS
- II Qt-free core: `scheduleLoopPass` lives in mg_core without Qt. PASS
- III Safe integrations: the output is opened only by an explicit choice as before; loss stops playback and reopens nothing. PASS
- IV Verified MIDI correctness: every note-on in a pass has its note-off inside the pass; tests check balance per pass. PASS
- V/VI Honest verification: mock port and logical playback, labelled as such; no speaker or hardware claim. PASS
- VII Provenance: unaffected. PASS

Post-design: PASS.

## Project Structure

```text
include/midigenesis/midi/output_schedule.h   # scheduleLoopPass
src/midi/output_schedule.cpp
include/midigenesis/qt/playback.h            # PcmSource::queuePcmAtLoopStart, swapsApplied, hasQueuedPcm
src/qt/playback.cpp
include/midigenesis/qt/transport.h           # TransportService::queueAtNextLoopStart
src/qt/transport.cpp
include/midigenesis/qt/midi_devices.h        # MidiOutputService::playLoop, queueLoopChange, loopPasses, looping
src/qt/midi_devices.cpp
tests/qt/test_loop_transport.cpp             # two slots
tests/qt/CMakeLists.txt                      # two CTest aliases
```

**Structure Decision**: behaviour in the existing transport and output services, schedule maths in the Qt-free core.

## Complexity Tracking

None.
