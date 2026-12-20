# Implementation Plan: Plan instrument name follows a program change (MG-1981)

**Branch**: `feat/g013-mgl` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1981-mg-1981-mgl-plan-and-diagnostics-system-persist-part-4/spec.md`

## Summary

`adjustTrack` in `src/mgl/transaction.cpp` already writes the new PROGRAM to the plan track and the score track. It now
also keeps the plan's INSTRUMENT honest: when the named instrument's catalogue program differs from the new program, the
name becomes `theory::instrumentForTrack(role, program)`'s profile when that lookup finds one by program (source
Program); otherwise the INSTRUMENT is removed and, if the track has no ROLE, `roleName(role)` is written as ROLE. The
transaction is copy-then-swap, so the change is all-or-nothing, appears in the plan diff and is undone with the rest.
The orchestrator's `resolveInstrument` already prefers a plan INSTRUMENT whose program matches, so the review resolves
by the new name with source `plan` with no change there.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: mg_core (mgl transactions, theory instrument catalogue); no new dependency

**Storage**: the project's plan (in memory; saved by the existing workspace paths)

**Testing**: CTest `mgl.instrument_name_follows_program`, an mg_core_tests program in tests/mgl

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: library (MGL transactions)

**Performance Goals**: one catalogue lookup per program change

**Constraints**: Qt-free mg_core; no MGL grammar or schema change; deterministic

**Scale/Scope**: one function edit, one test

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Native toolchains**: C++ only. Pass.
- **II. Offline, Qt-free core**: mgl and theory are mg_core. Pass.
- **III. Safe optional integrations**: no provider path touched. Pass.
- **IV. MIDI correctness**: the program written to the score is unchanged; only the plan's name follows it. Pass.
- **V. Proportionate verification**: one targeted test plus the existing transaction and orchestrator tests. Pass.
- **VI. Honest claims**: the plan no longer names an instrument the track does not play. Pass.
- **VII. Provenance**: none affected. Pass.
- Studio 2.0 rules (transactional changes, locks): the rewrite is inside the transaction; locked tracks are still
  refused first. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
src/mgl/transaction.cpp                                   (adjustTrack: instrument follows program)
tests/mgl/instrument_name_follows_program_check.cpp       (new)
tests/mgl/CMakeLists.txt                                  (mgl.instrument_name_follows_program)
```

**Structure Decision**: the rule lives in the transaction, so every proposer (orchestrator, MCP, CLI, agents) gets it.

## Complexity Tracking

None.
