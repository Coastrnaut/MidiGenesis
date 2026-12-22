# Implementation Plan: register warning before compile (MG-1972)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Move the register-versus-engine check that the opt-in lint already runs (`checkEngineRegisters` with `probeEngine`,
src/mgl/lint.cpp; `EngineProbe`, include/midigenesis/mgl/lint.h) into plan validation as a warning, and name a fitting
engine in both places. Validation reaches every surface through `checkArrangement(d_, reg_)` (src/mgl/arrangement.cpp,
called from src/mgl/semantic.cpp line ~76), which already iterates tracks with the registry; `mgl::checkPlan`
(src/mgl/editor.cpp) and the workspace commit preview use the same validator.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (mgl, generators) · **Storage**: none ·
**Testing**: CTest `mg_core_tests` check program · **Target Platform**: Windows x64 record; Linux/macOS dev ·
**Project Type**: library + CLI · **Performance Goals**: < 1 s added on an 8-track plan (FR-008) ·
**Constraints**: warning only; compile output and song hashes unchanged; no grammar change ·
**Scale/Scope**: one helper, one validator call, one registry row, one test

## Constitution Check

| Principle | Result |
|---|---|
| II Offline deterministic core | pass: probe is in-process on the catalogue fixture; fit choice is ordered |
| IV MIDI correctness | pass: no note output changes |
| V Proportionate verification | pass: one test with planted fault |
| VI Honest quality | pass: the compile path is proven to announce or refuse, never squeeze silently |

Post-design re-check: pass.

## Project Structure

```text
src/mgl/lint.cpp                     # new shared helper fittingEngine(role, lo, hi, reg, cache) next to probeEngine;
                                     #   checkEngineRegisters hint uses it
include/midigenesis/mgl/lint.h       # declare RegisterFit registerFit(const std::string& engine, TrackRole, int lo, int hi, const GeneratorRegistry&)
src/mgl/arrangement.cpp              # checkArrangement: warning mgl.sem.register_engine_fit per refusing (track, engine)
src/mgl/diagnostic_registry.cpp      # {"mgl.sem.register_engine_fit", 'w', 'a', ...} with name "register cannot host engine"
tests/mgl/register_warning_check.cpp # new: cases warn, none_fits, clean, lint_agrees, compile_honest, timing
tests/mgl/CMakeLists.txt             # mgl.register_warning
tests/fixtures/mgl/mg1972/           # narrow_lead.mgl, none_fits.mgl, fits.mgl
```

## Design notes

- Engines on a track: the same `trackEngines(t)` list the lint uses (track ENGINE plus section-override engines); drum
  roles and tracks without REGISTER are skipped (FR-001, edge cases).
- Fitting engine (FR-003): candidates = `gen::fallbackChain(role)` (include/midigenesis/generators/engine_limits.h)
  followed by `reg.list(true)` ids of that role in catalogue order, skipping the requested engine and duplicates; the first
  whose `probeEngine(id, role, lo, hi, reg)` is feasible. Probes are cached per (engine, role, lo, hi) in a map owned by
  the validation call (FR-008).
- Message: "engine <e> cannot play track '<t>' in REGISTER <lo>..<hi> (<n> semitones); it needs at least <m> semitones,
  e.g. <lo>..<lo+m>" + "; or use <fit>, which works in <lo>..<hi>" | "; no built-in engine of role <role> works in
  <lo>..<hi>". Path `/tracks/<i>/register`.
- Lint (FR-005): `lint.register.engine_minimum` keeps code and Error severity; its hint suffix "or choose an engine that
  works in a narrower band" becomes the same fit sentence.
- Compile honesty (FR-006): read path in src/mgl/compiler.cpp ~line 685 passes the REGISTER as `in.low/in.high`; a
  refusing engine either fails the cell or is replaced with `mgl.compile.engine_fallback` (CompileOptions::engineFallback,
  default true). The test compiles narrow_lead.mgl and asserts: every note of the requested engine's track lies in the
  register AND either a fallback diagnostic names the track or the result fails with the engine's code; zero notes with no
  diagnostic also fails.
- Goldens: any validate golden under tests/resources whose fixture has a too-narrow register gains the warning; regenerate
  with cmake/goldens_update.cmake and list each changed file in the commit (warnings only).

## Planted faults (for tasks)

- F1: the validator skips the new check → case warn fails.
- F2: `fittingEngine` returns a candidate without probing → case warn fails (named engine refuses).
- F3: compile runs the refusing engine and clamps its notes into the register without a diagnostic → case compile_honest fails.

## Complexity Tracking

None.
