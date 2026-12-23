# Implementation Plan: MG-3384 Tempo keeps its beat unit

**Branch**: `feat/r7-g096-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The offline plan records a tempo's beat unit, the number as written and the written text (`SongPlan::tempoBeat`), saved as
the optional plan JSON field `tempo_beat` only when the stated unit is not a quarter. The song is unchanged (MG-1408 already
converts to quarter notes). A new Qt-free check proves the elapsed time in the song, the preview schedule and an SMF export
and re-import, with the two planted faults of the draft.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (ai, generators, midi) | **Storage**: plan JSON (optional field) |
**Testing**: CTest `mg_core_tests tempo_beat_elapsed_check` | **Target Platform**: Windows x64 (Linux/macOS dev) |
**Project Type**: library | **Performance Goals**: n/a | **Constraints**: offline, Qt-free, stored plans unchanged |
**Scale/Scope**: 1 struct + JSON read/write in ai.cpp, 1 check program, 2 CTest rows

## Constitution Check

- Qt-free core: all code in mg_core (src/ai); the check links mg_core only. PASS.
- Offline default: no provider object on this path. PASS.
- Fixtures: no golden plan is made from a beat-unit prompt (grep of tests/resources for "dotted quarter", "half note =" finds none); plans without a beat unit are byte-identical. PASS.
- Interfaces: no new CLI command, MCP tool or schema literal; the plan JSON gains one optional field. PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h                    TempoBeat, SongPlan::tempoBeat
src/ai/ai.cpp                                  planToJson / planFromJson (tempo_beat), planFromConstraints sets it
tests/core_standalone/tempo_beat_elapsed_check.cpp   AC-1, AC-2, planted faults, JSON round trip
tests/core/CMakeLists.txt                      backlog.mg3384.ac01_dotted_quarter_elapsed, backlog.mg3384.ac02_export_reimport_elapsed
```

**Structure Decision**: the field lives in the plan beside `tempoEnd` (MG-2550), the same optional-field pattern.

## Complexity Tracking

None.
