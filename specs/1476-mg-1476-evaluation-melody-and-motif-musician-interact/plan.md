# Implementation Plan: Set a stress-marked lyric onto an existing melody

**Branch**: `feat/g015-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1476-mg-1476-evaluation-melody-and-motif-musician-interact/spec.md`

## Summary

Add `gen::setLyricOnMelody(lyric, timeMap, melody)` to the MG-1613 lyric prosody module. It reduces the melody to its
onsets (highest pitch per onset), then chooses consecutive onset groups for the syllables by an exact dynamic programme
that maximises (1) stressed syllables starting on a strong slot, (2) unstressed syllables starting off one, (3) shorter
groups early. It returns the groups and a report (set, left out, stressed, stressed on strong, share). Notes are never
changed.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (`lyric_prosody.h`: parseLyric, lyricStrongSlot; core TimeMap)

**Storage**: none

**Testing**: Qt-free program `lyric_setting_check`, test `core.melody.lyrics_stress_alignment`

**Target Platform**: Windows x64 of record; Linux/macOS dev

**Project Type**: native library

**Performance Goals**: O(S × N) time and memory (S ≤ 512 syllables, N ≤ 4,096 onsets → ≤ 2.1 M cells)

**Constraints**: deterministic; Qt-free; MG-1613 behaviour unchanged

**Scale/Scope**: lyric_prosody.h/.cpp + one test

## Constitution Check

- I. Native C++/CMake. PASS
- II. Offline, deterministic, Qt-free core. PASS
- III. Modular: new function beside MG-1613; `applyLyric` unchanged. PASS
- IV. MIDI correctness: melody notes untouched (tested). PASS
- V. Proportionate verification: one program test with planted cases. PASS
- VI. Honest claims: stress only from marks; the share is measured and reported, never guessed. PASS
- VII. Provenance/license: no lyric content from outside; fixtures are invented text. PASS

Post-design: PASS.

## Project Structure

```text
specs/1476-mg-1476-evaluation-melody-and-motif-musician-interact/ (plan, research, data-model, contracts, quickstart, tasks)
include/midigenesis/generators/lyric_prosody.h   # LyricGroup, LyricSetting, setLyricOnMelody
src/generators/lyric_prosody.cpp
tests/core_standalone/lyric_setting_check.cpp
tests/generators/CMakeLists.txt                  # registration
```

**Structure Decision**: extend the existing lyric module (same parser and strong-slot rule).

## Complexity Tracking

No violations.
