# Implementation Plan: The range check judges an instrument by its own range in every role (MG-4139)

**Branch**: `fix/check-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The hard gate's range check (`rangeReasons`, src/analysis/analysis.cpp:32-71) takes its instrument from
`theory::instrumentInSong` (src/theory/low_tuning.cpp:138-142), which after the tuned and opened-file cases calls
`instrumentForTrack` (src/theory/voice_counterpoint_instruments.cpp:344-350). That lookup matches role and program
together, so a cello (Strings, 42) in the bass role gets the bass default synth_bass E1..G4. The fix adds a lookup for
the check only, `instrumentForRangeCheck`: the tuned and opened cases first (unchanged), then the own-role entry, then
the program's entry in any role, then the role default. `instrumentForTrack` and `instrumentInSong` stay as they are, so
the composer and every other range user keep their notes. The gate result gains the range used per track and the check
version (2); analyze prints both, and the compile gate line names the version.

## Technical Context

**Language/Version**: C++20, MSVC (Windows primary), CMake presets
**Primary Dependencies**: mg_core (theory, analysis), the CLI
**Storage**: none
**Testing**: CTest; Qt-free `mg4139_range_check_check` (ac01..ac04) and CLI script `cli.mg4139_range_check`
**Target Platform**: Windows x64; Linux/macOS CI
**Project Type**: library + CLI
**Performance Goals**: no measurable change
**Constraints**: instrumentForTrack unchanged (ruling); committed plans keep their MIDI; CHART not read (ruling)
**Scale/Scope**: theory (1 function + 1 helper), analysis (gate result), CLI (analyze block, compile gate line), 4 analyze goldens

## Constitution Check

- Qt-free core: theory/analysis are mg_core. PASS
- Fixture hashes preserved or versioned: the analyze output gains one block (version 2); the legacy analyze goldens are
  updated by hand with that block only, every other byte the same; committed plans' MIDI checked against MG-4137's base
  table. PASS (explicit version change)
- Offline, no provider. PASS

## Project Structure

```text
include/midigenesis/theory/theory.h            + const InstrumentProfile* catalogueInstrumentForProgram(int program)
src/theory/voice_counterpoint_instruments.cpp  + that helper (instrumentForTrack untouched)
include/midigenesis/theory/low_tuning.h         + ResolvedInstrument instrumentForRangeCheck(song, role, program)
src/theory/low_tuning.cpp                       + implementation
include/midigenesis/analysis/analysis.h         + kRangeCheckVersion = 2, RangeUse, GateResult.ranges / rangeCheckVersion
src/analysis/analysis.cpp                       rangeReasons uses instrumentForRangeCheck; hardGate fills ranges
src/cli/main.cpp                                analyze: "hardGateRangeCheck": {tracks, version}
src/cli/mgl_cli.cpp                             gate line: "gate: fail (N reasons, range check 2)"
tests/core_standalone/mg4139_range_check_check.cpp, tests/cli/mg4139_range_check.cmake, registrations
tests/fixtures/r6_registry_report/legacy_analyze_all_*.json and the runtime-pin copies: + the block
```

## Complexity Tracking

None.
