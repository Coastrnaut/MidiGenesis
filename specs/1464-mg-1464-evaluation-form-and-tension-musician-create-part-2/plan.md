# Implementation Plan: MG-1464 sonata sections from the af_sonata engine

**Branch**: `feat/w1-g014-evaluation` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Two new public functions in the algorithmic-form module: `af::isSonataForm(labels)` and
`af::sonataFormNotes(sections, in, rng)`, which draws one theme pair and renders every section's role over the whole
span (one-bar lines, scale ranks, as the existing engine does). `composeSong` calls it once per part whose engine is
`af_sonata` when the song's sections form a sonata form, and then takes each section's notes from that plan instead
of calling the engine per section; all later per-section steps are unchanged. The registered `af_sonata` strategy and
`formPlan` are untouched, so every other use keeps its output.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: the MG-244 line helpers (`transpose`, `firstHalfTwice`, `makeLine`, `emit`, `scalePitches`).
**Storage**: none.
**Testing**: core program `tests/core_standalone/sonata_sections_check.cpp` (runner `mg_core_tests`), registered in
`tests/generators/CMakeLists.txt` as `core.engine.sonata_sections`; existing `test_algorithmic_form` stays as the
regression for FR-004.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: linear in bars; the existing 8192-step budget applies to the whole span.
**Constraints**: Qt-free core; deterministic for a seed; default outputs unchanged.
**Scale/Scope**: ~120 lines in algorithmic_form.cpp, ~25 in song.cpp, one test program.

## Constitution Check

- Principle II (offline, deterministic, Qt-free core): pass.
- Principle III (modular engines): pass. The registered engine is unchanged; the plan is a separate entry point.
- Principle V (proportionate verification): pass. One program checks every role relation; the existing engine test
  guards FR-004.
- Principle VII (no copied music): pass. Themes are seeded and original; sonata form is a general convention.

## Project Structure

```text
include/midigenesis/generators/algorithmic_form.h   SonataSpan, isSonataForm, sonataRole, sonataFormNotes
src/generators/engines/algorithmic_form.cpp         implementation
src/generators/song.cpp                             per-part plan in composeSong
tests/core_standalone/sonata_sections_check.cpp     new
tests/generators/CMakeLists.txt                     registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/sonata-plan.md](contracts/sonata-plan.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
