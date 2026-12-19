# Implementation Plan: MG-1498 phase step length

**Branch**: `feat/g017-evaluation` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The gradual phase shift strategy `mp_phase_shift` gains an integer parameter `step_bars` (1..16, default 2). The upper
voice's offset in run bar b becomes floor(b / step_bars) mod N and bar b is a drift bar when b mod step_bars equals
step_bars - 1. With the default the formula equals today's (floor(b / 2) mod N, odd bars drift), so every existing seed
renders the same notes. The setting is an ordinary strategy parameter, so MGL `PARAM step_bars = L` stores it in the
song text, the MGL formatter writes it back and the existing parameter checks refuse bad values.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC and Clang through the same code).
**Primary Dependencies**: generator registry (`ParamSpec`, `StrategyInput::param`, `checkParamValue`), MGL parser,
formatter and compiler (`mgl::parse`, `mgl::format`, compile to a `Composition`).
**Storage**: the song text (MGL) as today; no new storage.
**Testing**: `tests/core_standalone/phase_step_check.cpp` (runner `mg_core_tests`) registered in
`tests/generators/CMakeLists.txt` as `backlog.cap_0162.ac04_phase_step_length_setting`; existing
`test_minimalism_phase` stays green (default helpers unchanged).
**Target Platform**: Windows of record; Linux and macOS through the same code.
**Project Type**: core library (generators).
**Performance Goals**: unchanged (same loop).
**Constraints**: Qt-free core; default output byte-identical; generated catalogue references regenerated (the new
parameter appears in the catalogue metadata).
**Scale/Scope**: ~20 changed lines, one test program, regenerated catalogue references.

## Constitution Check

- Principle II (deterministic core): pass (seeded, pure function of seed and parameters).
- Principle IV (MIDI correctness): pass (default output identical, checked on seeds 1..20 against the old formula).
- Principle V (verification): pass (offset changes at group starts only for L = 1..4; save/reopen round trip; invalid
  values refused).
- Principle VI: pass (no musical quality claim).

## Project Structure

```text
include/midigenesis/generators/minimalism_phase.h   phaseOffset / phaseCycleBars gain a step argument (default 2)
src/generators/engines/minimalism_phase.cpp         step_bars parameter and the generalised offset / drift rule
tests/core_standalone/phase_step_check.cpp          new
tests/generators/CMakeLists.txt                     registration
tests/catalog/*.json, tests/resources/generated/... regenerated where the catalogue lists parameters
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/phase-step.md](contracts/phase-step.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
