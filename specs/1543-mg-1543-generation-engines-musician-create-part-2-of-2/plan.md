# Implementation Plan: Seed notes, verse theme reuse and an independent bass line

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

- AC-1: `isPitchedEngine` and `seedIndependenceNote` in `src/generators/catalog.cpp` beside `measureSeedSensitivity`
  (declared in `include/midigenesis/generators/math.h`).
- AC-2: `ComposeRequest::reuseTheme` (`include/midigenesis/generators/song.h`); a post-step in `composeSong`
  (`src/generators/song.cpp`) after the theme recurrence of the theme track, only when the flag is on.
- AC-4: `bassint::independentBassLine` in `src/generators/textures/bass_interaction.cpp` (declared in
  `include/midigenesis/generators/bass_interaction.h`).
Three core tests, written and compiled, not run.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: `mg_core` | **Testing**: `seed_note_check`
(`backlog.cap_0181.ac01_engine_seed_sensitivity_reported`, timeout 900: runs every pitched engine twice),
`verse_theme_reuse_check` (`backlog.cap_0181.ac02_verse_theme_restated_and_refit`), `independent_bass_check`
(`backlog.cap_0181.ac04_independent_bass_differs_in_pitch_only`), all in `tests/generators/CMakeLists.txt`

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Deterministic core | Pass |
| III. Modular engines | Pass: new functions and an opt-in flag |
| IV. MIDI correctness | Pass: rhythm kept, pitches inside the register |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI. Honest claims | Pass: unknown seed effect is said, not hidden |
| VII. Provenance | Pass: original rules |

## Project Structure

```text
include/midigenesis/generators/math.h, src/generators/catalog.cpp                    AC-1
include/midigenesis/generators/song.h, src/generators/song.cpp                       AC-2
include/midigenesis/generators/bass_interaction.h, src/generators/textures/bass_interaction.cpp   AC-4
tests/core_standalone/{seed_note_check,verse_theme_reuse_check,independent_bass_check}.cpp
tests/generators/CMakeLists.txt
```

## Requests

- GUI (generator browser) and CLI (`describe`): show `seedIndependenceNote`.
- CLI/MGL/MCP: a theme-reuse switch on song requests; a way to ask for the independent bass line.
- Lead: audit rows for the three tests.
