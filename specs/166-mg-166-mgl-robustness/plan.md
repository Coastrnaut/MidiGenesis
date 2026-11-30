# Implementation Plan: MG-166 MGL robustness

**Branch**: `worktree-agent-aa9a42e42997b4240` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free robustness harness (`include/midigenesis/mgl/robustness.h`, `src/mgl/robustness.cpp`): seeded byte/token-level
mutation of MGL text and JSON, SMF mutation, an adversarial plan library, and `checkInput` that drives every pipeline stage
with bounds checks (exceptions, time, diagnostic count, sanitization, formatter round trip, schema soundness). Add
`sanitizeText` and apply it in `DiagnosticSink::report` and `formatDiagnostic`. Fix every defect the campaigns find in the core
with typed diagnostics. Expose `midigenesis mgl fuzz` for longer local campaigns. Prove MIDI behaviour unchanged via existing
oracles, corpus pins and an SMF round-trip test.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: mg_core (MGL modules, core RandomStream, midi SMF reader/writer, MG-163 schema, MG-162 loadPlanSource)

**Storage**: none (seeds are existing fixtures and corpus)

**Testing**: tests/unit/test_mgl_robustness.cpp (determinism, adversarial library, text/JSON campaign 600, SMF campaign 400,
sanitization, MIDI round trip); CTest `cli.mgl_fuzz_*` (CLI campaign on corpus exercises, usage error); MG-166 mgl_check step
(core-only: adversarial library + short campaign)

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library + CLI + tests

**Performance Goals**: campaign suite < 120 s Debug

**Constraints**: valid-plan outputs unchanged (oracles, pins); no new dependency; deterministic

**Scale/Scope**: 1 new core module, diagnostic sanitization, defect fixes as found, CLI subcommand, tests, contract §9.15

## Constitution Check

I PASS; II deterministic seeded campaigns PASS; III no dependency PASS; IV invalid MIDI never produced (compile validates) PASS;
V test-first PASS; VI only tested properties claimed PASS; VII no external material PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/robustness.h   # NEW
src/mgl/robustness.cpp                 # NEW
include/midigenesis/mgl/diagnostic.h   # + sanitizeText
src/mgl/diagnostic.cpp                 # sanitize in report() and formatDiagnostic()
src/mgl/*.cpp                          # defect fixes found by the harness (typed diagnostics)
src/cli/mgl_cli.cpp                    # `mgl fuzz [--seed N] [--iterations N] PLAN...`
tests/unit/test_mgl_robustness.cpp     # NEW
tests/CMakeLists.txt, tests/core_standalone/mgl_check.cpp
specs/147-.../contracts/mgl-ast-v1.md   # §9.15
```

## Complexity Tracking

No violations.
