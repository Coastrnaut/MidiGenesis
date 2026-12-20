# Implementation Plan: Record with a count-in

**Branch**: `feat/g-pianoroll` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free count-in module (`midi/count_in`) builds the count-in plan from the song's tempo map and meter at the record
position: a playback-only composition (one percussion track on channel 10: wood-block clicks, optional kick and
hi-hats) and the count-in length in milliseconds. `TakeCapture` gets an opt-in start mode that drops notes begun before
the origin (the old "count as at the origin" behaviour stays the default). `MidiRecorder` gets count-in settings and a
click sink: with a count-in, start() hands the plan to the sink (MainWindow plays it on the chosen MIDI output) and
starts the capture at now + count-in length with the drop mode; stopping during the count-in keeps nothing and stops
the click. The Transport menu offers the count-in choice.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the recorder and menu

**Primary Dependencies**: existing recording (MG-522), MIDI output (MG-523), tempo map

**Storage**: none (session setting)

**Testing**: `backlog.cap_0204.ac01_record_with_count_in` (Qt-free: plan, capture drop, placement within a sixteenth
with up to 20 ms jitter, song and SMF export without click notes); recorder count-in in the GUI recorder tests

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: none beyond the existing output timer

**Constraints**: mg_core Qt-free; the click is never written to the song, take or export; MG-522 default unchanged

**Scale/Scope**: 0..2 bars

## Constitution Check

- I (Qt-free core): plan and capture rule in mg_core. Pass.
- II (offline, deterministic): local MIDI output only; same song, same plan. Pass.
- IV (MIDI correctness): click on channel 10 only during playback; export unchanged. Pass.
- V (verification): planted take with jitter and count-in notes. Pass.
- Song Workspace rule: the take is kept through the existing one-step apply. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/midi/count_in.h, src/midi/count_in.cpp     # plan
include/midigenesis/midi/recording.h, src/midi/recording.cpp   # opt-in drop-before-origin start
src/gui/midi_recorder.h/.cpp                                   # settings, click sink, start/stop
src/gui/mainwindow.cpp                                         # Transport menu, sink -> MIDI output
tests/core_standalone/record_count_in_check.cpp, tests/pianoroll.cmake
```

**Structure Decision**: extend the MG-522 recording module; no export file changes.

## Complexity Tracking

None.
