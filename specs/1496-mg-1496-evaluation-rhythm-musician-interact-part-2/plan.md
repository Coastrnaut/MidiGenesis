# Implementation Plan: MG-1496 infill controls

**Branch**: `feat/g016-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

An optional `InfillControls` member on `edit::RegenSpec` (range, polyphony, per-bar density, busyness). In
`regenerateRegion` the controls run on each selected track's fresh candidates after the existing context, motif and
listening steps and their protection pass, and before `resolveFreshNotes`, in the order range, busyness, density,
polyphony. Invalid values are refused with `regen.bad_controls` in the up-front validation, before the copy is built.
`RegenReport` gains five counters. With `controls` unset nothing runs and every result is identical.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: `edit::RegenSpec`, `regenerateRegion`, `RegenReport`, `TimeMap` (tickToBar, ticksPerBar,
ticksPerBeat, barToTick, ppq), `gen::GeneratorRegistry` (tests plant a toy engine).
**Storage**: none.
**Testing**: `tests/core_standalone/infill_controls_check.cpp` (runner `mg_core_tests`) registered in
`tests/core/CMakeLists.txt` as `backlog.cap_0162.ac02_infill_honours_controls`; existing regen tests (`core.regen_*`)
run unchanged.
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library.
**Performance Goals**: linear in candidates per bar (sorting within a bar); negligible against the engine run.
**Constraints**: Qt-free; no change without controls; `src/generators` must not reference the metric registry (seam
rule) and does not.
**Scale/Scope**: ~150 lines in edit.cpp, ~20 in edit.h, one test.

## Constitution Check

- Principle III (locks, transactional changes): pass (controls only drop or transpose fresh notes; kept notes, locks,
  scope checks and the report check are unchanged and still run after).
- Principle IV (deterministic): pass (stable orders, no random draws).
- Principle V (verification): pass (a toy engine writes out-of-range chords and busy bars; each limit is checked per
  bar; unset controls give the same event hash as before).

## Project Structure

```text
include/midigenesis/generators/edit.h               InfillControls, RegenSpec::controls, RegenReport counters
src/generators/edit.cpp                             validation + applyInfillControls
tests/core_standalone/infill_controls_check.cpp     new
tests/core/CMakeLists.txt                           registration
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/infill-controls.md](contracts/infill-controls.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
