# Implementation Plan: The phrase-end check tests the engine itself (MG-4153)

**Branch**: `fix/check-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only. A new Qt-free check, `phrase_end_engine_check`, compiles MG-2714's plan with each phrase engine wrapped
under a test id. The wrapper records the facts the compiler hands the engine (one input per section) and runs the real
engine. The check then runs the real engine directly through the registry on each recorded input and reads its own
notes at the 4 declared ends. The planted run reuses the inputs with the phrase ends removed. A test engine that is told
the ends and ignores them is reported by the direct check, while its compiled notes close (the compiler's closing,
compiler.cpp:894), kept as the compiled case beside it.

## Technical Context

**Language/Version**: C++20 (MSVC primary)
**Primary Dependencies**: mg_core (generators registry, mgl compiler)
**Testing**: CTest `core.mg4153_phrase_end_engine.{direct,planted,ignoring}`
**Constraints**: no product file changes; MG-2714's tests untouched; no build or run now (combined build later)
**Scale/Scope**: 8 phrase engines x 5 seeds x 2 sections

## Constitution Check

- Qt-free core: the check links mg_core only. PASS
- Fixture hashes: no output changes. PASS
- Offline: no provider. PASS

## Project Structure

```text
tests/core_standalone/phrase_end_engine_check.cpp   new
tests/generators/CMakeLists.txt                       register 3 cases beside backlog.r8_441
```
