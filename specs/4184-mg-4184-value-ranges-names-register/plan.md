# Implementation Plan: The value-range command tries REGISTER or says that it does not

**Branch**: `fix/sheet-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`identicalOutputRanges` gains one number per track with a REGISTER: both ends moved together by every whole semitone from
-6 to +6. A move that leaves MIDI 0..127 is not compiled. A new Qt-free list `settingsNotTried()` names the settings the
command never tries, and `mgl validate --value-ranges` prints it as its last line, `not tried: ...`. The plan and its notes
are only read.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core (Qt-free) | **Storage**: none
**Testing**: mg_core_tests (new Qt-free check program, reads docs/mgl/grammar.md for the keyword table), a CMake
person's-way script over `midigenesis mgl validate --value-ranges` and `mgl compile`
**Target Platform**: Windows x64 (primary), Linux/macOS dev | **Project Type**: library + CLI
**Constraints**: offline; no grammar change; no change of notes or of any compiled byte | **Scale/Scope**: up to 13
compiles more per track with REGISTER (still under the 40-number limit)

## Constitution Check

- Qt-free core: value_ranges.cpp stays in src/mgl, no Qt, no I/O (the grammar file is read by the test only). PASS
- Offline by default: no network. PASS
- Fixture hashes: no notes change. One existing assertion changes: plan_honesty_check `identicalRanges` counts the numbers
  left over by a limit of 1 in a plan whose BASS has a REGISTER, now 2 instead of 1 (the REGISTER is a number); the comment
  says so. PASS (an output count, recorded in the commit)
- A spec and a test on the person's way with a planted fault for each AC. PASS

## Project Structure

```text
include/midigenesis/mgl/value_ranges.h   ValueRangeOptions/Report unchanged; new settingsNotTried(); header comment
src/mgl/value_ranges.cpp                 Number gains `step` (1 = every whole unit) and `valid`; numbersOf adds REGISTER
src/cli/mgl_cli.cpp                      printValueRanges prints "not tried: ..." last
tests/core_standalone/value_ranges_register_check.cpp   new: modes register, nottried REPO, same, planted
tests/cli/value_ranges_register.cmake    new: person's way, PLANT=ON fails
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt, core-step-dropped-tests.tsv, test-audit.tsv (after the build)
tests/mgl/plan_honesty_check.cpp         valuesLeft 1 -> 2 (see above)
docs/mgl/README.md                       one sentence
```

## Design

- REGISTER number: path `/tracks/<i>/register`, what `track T REGISTER L..H moved by semitones`, value 0, low -6, high 6,
  whole, step 1; put: `registerLow/High = midiPitchName(pitchToMidi(end) + v)`; valid: both moved ends in 0..127. Added after
  the track's DENSITY, VARIATION and PARAM numbers and before its IN overrides. A REGISTER whose ends do not parse is skipped
  (the plan would not compile).
- valuesToTry: with step 1 it lists every whole value from low to high; otherwise as today (11 values), so the other lines
  keep "(11 values tried)".
- sameNotes returns false for a value that is not valid, without compiling.
- settingsNotTried(): a fixed sorted list: CC, CHANNEL, ENGINE, FOLLOW, HARMONY, INSTRUMENT, KEY, METER, MUTE, PICKUP, PPQ,
  PROGRAM, ROLE, SECTIONS, TEMPO, THEME, TYPE, VELOCITY (the grammar's TRACK items, SECTION items and IN overrides plus the
  song settings, less the six tried).

## Phase 0 / Phase 1

research.md (decisions), data-model.md (the number), contracts/output.md (the two output lines), quickstart.md.
