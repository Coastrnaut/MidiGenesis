# Implementation Plan: Region generation reads a chosen section

**Branch**: `feat/g-musician-tools` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`RegenSpec` gains `std::optional<int> contextSection` (1-based). `regenerateRegion` checks it (context arm only:
`regen.context_required`; outside the list, zero bars or overlapping: `regen.context_section`) and passes the section's
tick window to a new `buildRegionContext` overload with a `ContextWindows` argument. The before or after side then uses the
section window (notes, chords, own nearest note); `motifHook` already reads the before window, so the echoed line becomes
the whole section. The report gains `contextSection` and the window. Unset keeps the old code path, so the output stays
byte-identical.

## Technical Context

**Language/Version**: C++20, Qt-free (mg_core generators)

**Primary Dependencies**: MG-1061 region_context, MG-1062 motif_context, edit.cpp regenerateRegion

**Storage**: none

**Testing**: CTest `backlog.cap_0567.ac01_generate_with_chosen_section_context`; unchanged `core.region_context_standalone`,
motif continuity and fair A/B checks

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: library change in the Qt-free core

**Performance Goals**: no measurable change (one window per side)

**Constraints**: byte-identical without a chosen section; no Qt; deterministic

**Scale/Scope**: two headers, two sources, one test

## Constitution Check

- **I Platforms**: PASS. **II Local-first, deterministic**: PASS. **III Modular**: extends MG-1061 without a new module.
  PASS. **IV MIDI correctness**: only the context changes; the write path and protections are as before. PASS. **V Honest
  verification**: planted one-bar fault. PASS. **VI No unsupported claims**: no quality claim. PASS. **VII Provenance**:
  the report names the section. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

```text
include/midigenesis/generators/edit.h, region_context.h
src/generators/edit.cpp, region_context.cpp
tests/core_standalone/section_context_check.cpp, tests/CMakeLists or the region-context cmake file
```

Note: src/generators is slot 4's area; the change is additive (a new field, a new overload).
