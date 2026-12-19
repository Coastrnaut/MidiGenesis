# Implementation Plan: MG-1467 section texture trace

**Branch**: `feat/w1-g014-evaluation` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new read-only analysis in mg_core: `sectionTexture(song)` gives one row per section (count, roles, entered, exited)
and `partTrajectories(song)` one row per track (sounding flags, entry and exit sections); `sectionTextureText` and
`partTrajectoryText` give the one-line text forms of the clarifications. A test program with two parts covers the
acceptance item and the carried MG-1505 item on a planted song.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `Composition` (score.h: sections, tracks, time map), `roleName`.
**Storage**: none.
**Testing**: `tests/core_standalone/section_texture_check.cpp` (runner `mg_core_tests`), parts `texture` and
`trajectory`, registered in `tests/analysis/CMakeLists.txt` as `backlog.cap_0144.ac01_trace_role_entrie_exit_section`
and `backlog.cap_0166.ac01_show_entering_dropped_voice`.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: O(notes × sections) at most; songs are small.
**Constraints**: Qt-free, read-only, deterministic.
**Scale/Scope**: ~120 lines of code, one header, one test program.

## Constitution Check

- Principle II: pass (src/analysis is in mg_core, pure function).
- Principle V: pass (planted song; each rule has a check).
- Principle VI: pass (a description of the texture; no quality reading).

## Project Structure

```text
include/midigenesis/analysis/section_texture.h   new
src/analysis/section_texture.cpp                 new (globbed into mg_core)
tests/core_standalone/section_texture_check.cpp  new
tests/analysis/CMakeLists.txt                    registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/section-texture.md](contracts/section-texture.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
