# Implementation Plan: A/B player passage audition within the render memory limit

**Branch**: `feat/w1-g001-provider` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The MG-500 A/B plan gains one Qt-free operation, `auditionPassage`, in the export library (mg_core). It maps a bar range
of side A or B to frames through that side's own tempo map, compares the passage audio size with the MG-548 rendered
audio limit before rendering (refusing above it), renders only that slice with the original offline synthesizer
(`audio::renderRegion`, sample-identical to the same frames of a whole render), optionally keeps it in the MG-518 render
cache under an audition scope, and reports passage bytes, the program's peak and steady memory (platform seam) and the
kept bytes, with a plain sentence.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: mg_core only (export/audio, export/render_cache, core/platform)
**Storage**: none (memory only; the render cache is in memory)
**Testing**: one CTest program in `mg_core_tests`: `backlog.cap_0001.ac01_audition_section_local_render_within`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library function in the core
**Performance Goals**: render time proportional to the passage, not the song
**Constraints**: Qt-free core, no network, song and candidate never written
**Scale/Scope**: one function, one report struct, one test

## Constitution Check

- Principle II (local-first, offline, deterministic, Qt-free core): pass. Export library is mg_core; renders locally;
  no network.
- Principle V (proportionate, honest verification): pass. One test with the planted skip case.
- Principle VI (honest quality): pass. Memory figures are labelled as process figures; unknown is stated, never 0.
- Principle VII (privacy): pass. Nothing leaves the computer.

Re-check after design: unchanged, pass.

## Project Structure

```text
include/midigenesis/export/ab_audition.h        # + PassageAudition, auditionPassage
src/export/ab_audition.cpp                      # + implementation
tests/core_standalone/ab_passage_audition_check.cpp   # new
tests/core/CMakeLists.txt                       # registration
```

## Phase 0/1 artifacts

- [research.md](research.md), [data-model.md](data-model.md), [contracts/passage-audition.md](contracts/passage-audition.md),
  [quickstart.md](quickstart.md)
