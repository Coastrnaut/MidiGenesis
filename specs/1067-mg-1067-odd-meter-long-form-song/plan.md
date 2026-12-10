# Implementation Plan: Odd meter and long form in song from source

**Branch**: `round8/mg-1063-1067-rhythm` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-1066 request with a target meter, additive groups, a pickup (length, policy) and run limits (cancel
token, deadline with an injectable clock, note limit). Validation refuses meter changes inside the source, meter
conversion (an equal target meter is accepted, FR-008), drum groups that do not sum to an x/8 numerator (`bad_groups`)
and bad pickup lengths or policies (`bad_pickup`). For x/8 sources the generated Drums role uses the MG-1065 additive pattern. The pickup
policy `into_next` re-places the source's pickup notes before carried cycles only. Cancellation, deadline and note
limit return errors and never a partial composition. With none of the new fields set the MG-1066 output is unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang dev)
**Primary Dependencies**: MG-1066 song_from_source, MG-1065 additiveDrumPattern, core jobs::CancelToken, TimeMap
**Storage**: N/A
**Testing**: `song_from_source_meter_check` (`core.song_from_source_meter`) with independent tick tables, a counting
cancel hook and a fake clock; `core.song_from_source` unchanged
**Target Platform**: Windows x64 record; Linux/macOS dev
**Project Type**: library
**Performance Goals**: the 96-bar song well under a second (logged, not asserted)
**Constraints**: Qt-free, deterministic output (clock only gates), no network/provider/file I/O
**Scale/Scope**: song_from_source.h/.cpp extended; 1 test + cmake fragment

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 | PASS |
| II Offline deterministic core | Clock never shapes output; seeded substreams | PASS |
| III Modular engines | Reuses MG-1065 unit and MG-1066 composer | PASS |
| IV Verified MIDI correctness | Independent tick tables per meter | PASS |
| V Test-first evidence | Fixtures and planted limits first | PASS |
| VI Honest quality | No listening claim; timing logged only | PASS |
| VII Provenance | Original rules | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/arrange/song_from_source.h   # + targetMeter, additiveGroups, pickupTicks, pickupPolicy, limits
src/arrange/song_from_source.cpp
tests/core_standalone/song_from_source_meter_check.cpp, tests/song_from_source_meter.cmake
```

**Structure Decision**: the plan entry's files (`song_from_source.*`); a separate check file keeps MG-1066's test
byte-for-byte untouched.

## Complexity Tracking

None.
