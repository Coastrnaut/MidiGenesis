# Implementation Plan: Hook checks on actual notes (POP-01)

**Branch**: `round8/mg-1054-1058-findings` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1056-mg-1056-hook-checks-actual-notes/spec.md`

## Summary

A Qt-free analysis unit that asks three existing engines (`motif_repetition`, `motif_sequence_up`,
`phrase_contrasting_period`) through `GeneratorRegistry::builtin().run` for up to three 2-4 bar Lead hooks over the
song's key, chords and time map, then checks each hook's actual notes (bounds, length, note count, identity,
phrase, rhythm, contour, repetition, strong-beat chord tones via the engines' `isStrongBeat` and `Context::chordAt`)
and records the results as MG-1054 findings. Invalid and identical candidates are rejected with reasons; no score.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core generators (registry, `StrategyInput`, `Context`, `isStrongBeat`), core (random,
score, time, json), analysis (MG-1054 `Finding`, `findingsJson`), arrange (`roleWindow` for the default range centre)

**Storage**: N/A

**Testing**: new `core.hook_checks` (tests/core_standalone/hook_checks_check.cpp): hand fixtures for every check,
invalid/identical/transposed fixtures, an unusual-but-valid fixture, determinism (two runs byte-identical), count and
bounds of a generated set

**Target Platform**: Windows x64 record; Linux/macOS dev

**Project Type**: library

**Performance Goals**: at most 12 engine runs per request (3 slots x 4 attempts)

**Constraints**: Qt-free; deterministic; chord snap off (the check, not the engine, reports chord tones); no score

**Scale/Scope**: 1 header, 1 source, 1 test, 1 cmake fragment

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I | portable C++ | PASS |
| II | seeded substreams, deterministic, offline | PASS |
| III | analysis calls the generator registry (existing mg_core dependency direction: analysis already includes generators) | PASS |
| IV | no MIDI I/O | PASS |
| V | hand fixtures first | PASS |
| VI | no catchiness score, no singability claim (FR-006) | PASS |
| VII | built-in engines only, no copied melodies | PASS |

## Project Structure

```text
include/midigenesis/analysis/hook_checks.h
src/analysis/hook_checks.cpp
tests/core_standalone/hook_checks_check.cpp
tests/hook_checks.cmake (included from tests/CMakeLists.txt)
```

**Structure Decision**: analysis module (with findings.h); generation and checks separated so a caller can check
hooks it made elsewhere (`checkHook`).

## Complexity Tracking

None.
