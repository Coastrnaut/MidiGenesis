# Implementation Plan: The bridge keeps its tempo change after a template (MG-3919)

**Branch**: `feat/r7-g093-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Split of**: MG-2118 part d ([plan row MG-2118d](../2118-mg-2118-exported-midi-or-package-system-persist-part-1-of-2/plan.md))

## Summary

Add a `bridge` case to the existing template tempo check (MG-1585) and register it as
`backlog.cap_0501.ac05_keep_relative_tempo_change_when_appl`. The case moves a bridge with two tempo changes from bars 9-12 to
bars 13-16 and checks each change's offset from the placed bridge's start; a planted map with the changes at their source ticks is
refused. Product code changes only if the case fails.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core only (arrange/templates); no Qt
**Storage**: none
**Testing**: mg_core_tests program `template_tempo_check`, case selected by its first argument
**Target Platform**: Windows x64 (Linux/macOS CI build the same test)
**Project Type**: library test
**Performance Goals**: under 1 s
**Constraints**: offline; existing test name, checks and output unchanged (FR-004)
**Scale/Scope**: one test file, two CMake lines, one tsv row

## Constitution Check

- Qt-free core: the test links mg_core only. Pass.
- No provider, no spend, no mocks counted as models. Pass.
- Planted fault: `absolute-tick` refused. Pass.
- Byte identity: no product change planned; songs without tempo changes keep one tempo point (SC-003). Pass.

## Project Structure

```text
tests/core_standalone/template_tempo_check.cpp   # MG_TEST_MAIN -> MG_TEST_MAIN_ARGS; new case `bridge`
tests/core/CMakeLists.txt                         # add_test ac05 with argument bridge
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # one sorted row
src/arrange/templates.cpp                         # only if the case finds a gap
```

## Design notes

- The check is a function of a tempo map and the expected (tick, BPM) list; the test calls it on the result and on the planted copy.
- Expected points: 100 at 0; 84 at 12 bars + 2 beats; 100 at 15 bars; and 100 at 16 bars only if the adaptation writes a point there
  (the check reads `bpmAt` at the listed ticks and around them, not the number of points, apart from the single-tempo case).
