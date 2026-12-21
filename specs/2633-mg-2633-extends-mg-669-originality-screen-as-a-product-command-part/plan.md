# Implementation Plan: Inner-voice location in the screen (MG-2633 AC-1)

**Branch**: `feat/g-originality-perf` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

In `src/analysis/originality_screen.cpp`, all_voice branch only: for each source, take the MG-687 voice lines
(`voiceLines`) of every pitched track of the song and of the reference song, index each reference line's 5-interval
windows (6 notes, the MG-1243 minimum) in a hash map, and for each song line extend every seeded match to the longest
exact interval run; keep the longest per (song track+voice, reference track+voice) pair. Report them in
`voice_locations` {tolerance, entries, dropped}, and set `located`/`located_reason` on each representation entry. The
top mode is untouched. New mode `inner_voice_locate` of tests/core_standalone/screen_modes_check.cpp, test
`backlog.r8_360.ac01`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (motif_search voiceLines, originality_screen)
**Storage**: none | **Testing**: CTest core program screen_modes_check (new case) | **Target Platform**: all
**Project Type**: library | **Performance Goals**: linear in notes per line pair via 6-note window index
**Constraints**: top-mode bytes unchanged; Qt-free; deterministic | **Scale/Scope**: one source file, one test case

## Constitution Check

I-VII PASS (C++, offline, no integrations, MIDI read-only, planted verification, no originality claim wording added, synthetic material). Post-design PASS.

## Project Structure

```text
src/analysis/originality_screen.cpp
include/midigenesis/analysis/originality_screen.h   (constant kScreenMaxVoiceLocations = 64)
tests/core_standalone/screen_modes_check.cpp
tests/screen_modes_core.cmake (registration)
tests/governance/gate_core_step/core-step-dropped-tests.tsv (if outside the core filter)
```

## Complexity Tracking

None.
