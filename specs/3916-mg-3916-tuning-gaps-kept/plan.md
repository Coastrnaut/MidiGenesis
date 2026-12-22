# Implementation Plan: Tuned notes keep their tuning when no bend channel is free (MG-3916)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: `specs/3916-mg-3916-tuning-gaps-kept/spec.md`; parent plan section a of
`specs/2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/plan.md`.

## Summary

`applyTuning` (src/midi/tuning_table.cpp) plays a note that found no free channel on its part's channel with whatever bend that
channel has, and only counts it. The fix moves those notes into `retune`, after the part's bends are known. For each one it picks
the first of the part's channels where the bend does not change during the note and no other note of the same key overlaps it.
It writes a MIDI Tuning Standard real-time single-note tuning change for that key before the note-on, compensating for the
channel's bend at the note's start, and a restoring change after the note-off. Once per used channel it writes RPN 0x0003 = 0
(tuning program 0) at tick 0. A note with no such channel keeps today's route and is counted as not kept. `SmfTuningGap` gains
`keyTuned` and `notKept` counts. `makeExportDropReport` (src/export/package.cpp) adds `tuning_gap` items. Today they are left out.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (Qt-free)
**Testing**: `tuning_gap_kept_check` in mg_core_tests, registered as `backlog.cap_0501.ac01_fix_remaining_midi_export_drop`
**Target Platform**: Windows x64 of record; Linux and macOS build the same core
**Constraints**: songs without a tuning record and tuned songs without gaps keep their bytes; every key-tuned note within 1 cent
**Scale/Scope**: about 80 lines of product code, one test

## Constitution Check

- II Offline deterministic core: mg_core only, no Qt or network; the messages are a pure function of the song. Pass.
- IV Verified MIDI correctness: standard universal real-time SysEx (MIDI Tuning Standard single-note change) and the registered
  tuning-program parameter; the file is read back in the test. Pass.
- V and VI: one targeted test with a planted fault, and the report says what was changed or not kept. Pass.
Re-checked after design: no change.

## Project Structure

```text
include/midigenesis/midi/smf.h              # SmfTuningGap: keyTuned, notKept
src/midi/tuning_table.cpp                    # applyTuning / retune: key tuning
src/midi/smf.cpp                             # describe(): "tuned by key"
src/export/package.cpp                       # makeExportDropReport: tuning_gap items
tests/core_standalone/tuning_gap_kept_check.cpp
tests/core/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
```

## Complexity Tracking

None.
