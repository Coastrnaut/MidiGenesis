# Implementation Plan: MG-2024 label material reuse

**Branch**: `feat/g017-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

`ComposeRequest` gains `shareLabelMaterial` (default false). With it on, `composeSong` (1) decides once, after the
sections are planned, which later section shares with which earlier one (same type, bar count, energy, declared
tension and, with an arrangement template, the same part list), (2) at the harmony step copies the first section's
chord events into each sharing section instead of generating a progression for it, and (3) after groove and
humanization (before the lyric and the final-chorus lift) replaces each sharing section's notes in every track with
the first section's notes moved to the sharing section's start. The report gets one note per shared section and one
per unshared same-label section with its reason. The song package writes the flag only when it is on, so existing
packages are byte-identical.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `composeSong`, `Section` (label, type, startBar, bars, energy, tension), `ChordEvent`,
`TimeMap::barToTick`, arrangement templates (`templateSectionHasRole`), the song package (src/export/package.cpp).
**Storage**: song package JSON key `shareLabelMaterial` (written only when true).
**Testing**: `tests/core_standalone/label_material_check.cpp` (runner `mg_core_tests`) registered in
`tests/generators/CMakeLists.txt` as `generators.label_material_reuse`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library (generators).
**Performance Goals**: one copy per sharing section; negligible.
**Constraints**: Qt-free core; off = byte-identical (the new code runs only when the flag is set; the harmony stream is
consumed exactly as before when off).
**Scale/Scope**: ~80 lines in song.cpp, 2 in song.h, 2 in package.cpp, one test.

## Constitution Check

- Principle II (deterministic core): pass (pure function of the request).
- Principle IV (MIDI correctness): pass (copied notes keep valid ranges; the composition is validated as before).
- Principle V (verification): pass (shared choruses and verses equal by offset on 5 seeds; off-path unchanged and not
  vacuous; unequal lengths not shared and reported; package round trip).
- Principle VI: pass (no musical quality claim; sharing is a construction rule, not a measured improvement).

## Project Structure

```text
include/midigenesis/generators/song.h        ComposeRequest::shareLabelMaterial
src/generators/song.cpp                      share plan, harmony copy, note copy, report notes
src/export/package.cpp                       write/read shareLabelMaterial (only when true)
tests/core_standalone/label_material_check.cpp  new
tests/generators/CMakeLists.txt              registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/label-material.md](contracts/label-material.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
