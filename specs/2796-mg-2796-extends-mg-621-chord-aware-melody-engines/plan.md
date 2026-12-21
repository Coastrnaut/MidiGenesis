# Implementation Plan: A theme that does not fit the harmony loop follows the chords in its repeats

**Branch**: `feat/g-engines-3` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Sound rules 2 (MG-3487) gain a second rule. After a theme cell is placed, and when the theme does not fit the harmony
loop of its section, the existing `FOLLOW HARMONY` snap runs on the notes of the second and later statements. The
compiler and the plan lint call the same function.

## Technical Context

**Language/Version**: C++20. **Dependencies**: none new. **Storage**: the MG-3487 mark in the song metadata.
**Testing**: CTest `backlog.r8_523.ac01` and the existing theme, lint and corpus tests.
**Constraints**: mg_core without Qt; deterministic; songs without a changed note stay byte-identical.

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free, deterministic core | Pass: no random draw, no I/O |
| Compatibility | Pass: sound rules 1 give the earlier notes; stored songs replay unchanged |
| Honest claims | Pass: a note names each changed cell; no claim about quality |
| Tests | Pass: planted three-over-four plan and controls |

No violation before or after the design.

## Project Structure

```text
include/midigenesis/mgl/theme_follow.h, src/mgl/theme_follow.cpp   loop test per cell, repeatsFollowHarmony
src/mgl/compiler.cpp                                               the rule, note, mark, motif use text
src/mgl/lint.cpp                                                   the same pitches
tests/core_standalone/theme_repeat_check.cpp                       new check
```
