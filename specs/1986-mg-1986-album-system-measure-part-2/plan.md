# Implementation Plan: Album transition detectors (MG-1986)

**Branch**: `feat/w1-g027-album` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free core reading that, for every section start after the first, reads the last bar before it (the window) and
the bar before that (the window before), and reports three devices by stated note-level rules: thinning, sweep and ramp.
An album variant runs it over songs in album order. Each rule and threshold is written in the transition design doc
(`contracts/transition-detectors.md`), and the code follows it.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets) | **Primary Dependencies**: mg_core only (score, time map, JSON)
**Storage**: none | **Testing**: CTest program `transition_detectors_check` in mg_core_tests (tests/composer.cmake)
**Target Platform**: Windows x64 (Linux/macOS dev) | **Project Type**: library (mg_core analysis)
**Performance Goals**: linear in notes per boundary | **Constraints**: Qt-free, offline, deterministic, canonical JSON
**Scale/Scope**: one song or an album of songs

## Constitution Check

- Qt-free core (Principle: core never links Qt): new code in src/analysis, mg_core only. PASS.
- Offline, no provider: pure reading. PASS.
- No quality claims from metrics: the report states presence only (FR-005). PASS.
- Spec Kit folder and tests: this folder; test `album.transition_detectors`. PASS.

## Project Structure

```text
include/midigenesis/analysis/transition_detectors.h   # types, functions, schema names
src/analysis/transition_detectors.cpp                 # rules
tests/album/checks/transition_detectors_check.cpp     # planted songs and controls
tests/composer.cmake                                  # registration (album.transition_detectors)
```

**Structure Decision**: one analysis module beside the MG-1985 section-end reading (same window helpers pattern); no
command (clarification 4).

## Phases

- Phase 0: [research.md](research.md). Phase 1: [data-model.md](data-model.md),
  [contracts/transition-detectors.md](contracts/transition-detectors.md), [quickstart.md](quickstart.md).
- Post-design constitution check: unchanged, PASS.

## Plan step (Skill tool, 2026-12-19)

Re-run through `/speckit-plan`: no NEEDS CLARIFICATION in the technical context; the constitution check passes before
and after design; research.md, data-model.md, contracts/transition-detectors.md and quickstart.md agree with the spec
and with the built code (sweep evidence: longest run, earliest on ties). No artifact changed.
