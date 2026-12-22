# Implementation Plan: A cadence goal is checked when the chords are given by name (MG-4137)

**Branch**: `fix/check-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The plan check (`checkHarmony`, src/mgl/harmony.cpp:237-260) compares a CADENCE goal only when both chords are numerals
(l.252 `if (!isRomanNumeral(last) || !isRomanNumeral(prev)) continue;`). Effects (`hearCadences`,
src/mgl/direction_effects.cpp:282-299) sets `confirmed` from the heard chords alone and prints ": as planned"
(l.370-373). The fix reads a chord name as a degree of the key in force, classifies the cadence on degrees, and uses one
shared reading in both places. Effects marks a goal it could not read as not checked and never says "as planned" for it.

## Technical Context

**Language/Version**: C++20, MSVC (Windows x64 primary), CMake presets
**Primary Dependencies**: mg_core only (theory, mgl); no Qt in the touched code
**Storage**: none
**Testing**: CTest; one Qt-free check program (`mg4137_cadence_names_check`) plus one CLI script test (`cli.mg4137_cadence_names`)
**Target Platform**: Windows x64 (Linux/macOS CI compile the same code)
**Project Type**: library + CLI
**Performance Goals**: no measurable change (one degree lookup per goal)
**Constraints**: notes unchanged; no MGL grammar/schema change; no new diagnostic code; numeral findings byte-identical
**Scale/Scope**: 4 source files, 2 headers, 2 tests

## Constitution Check

- Qt-free core: theory and mgl stay Qt-free (touched files are mg_core). PASS
- Offline default / no provider: nothing outbound. PASS
- Preserve fixture hashes or version explicitly: compile path untouched; AC-4 test proves notes for every committed plan
  with a goal. PASS
- MIT, no imitation: n/a. PASS
- Spec Kit per MG id: this folder. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4137-mg-4137-cadence-checked-with-chord-names/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cadence-reading.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/theory/theory.h      + classifyCadence(RomanChord, RomanChord), romanOfChord(Chord, KeySignature)
src/theory/harmony.cpp                   string classifyCadence delegates to the degree overload; romanOfChord
include/midigenesis/mgl/harmony.h        + CadenceReading readCadence(prev, last, optional<KeySpec>)
src/mgl/harmony.cpp                      checkHarmony cadence block uses readCadence
include/midigenesis/mgl/direction_effects.h  HeardCadence + goal ("met" | "missed" | "not_checked"), goalReason
src/mgl/direction_effects.cpp            hearCadences reads the goal; text and JSON show it
tests/core_standalone/mg4137_cadence_names_check.cpp, tests/mgl/CMakeLists.txt
tests/cli/mg4137_cadence_names.cmake, tests/cli/CMakeLists.txt
```

**Structure Decision**: the reading lives in theory (degrees) and mgl (text plus key in force), so validate and effects
share one function. No file owned by another agent (FAULT-BRIEF list) is touched.

## Complexity Tracking

None.
