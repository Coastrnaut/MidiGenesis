# Implementation Plan: MG-2379 critique iteration policies

**Branch**: `feat/r7-g060-evaluation` (feature `2379-mg-2379-extends-mg-219-critique-iteration`) | **Date**: 2026-12-22 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2379-mg-2379-extends-mg-219-critique-iteration/spec.md`

## Summary

MG-219's critique loop accepts a round when the measured finding load drops by the margin. MG-2379 adds four opt-in
policies (collateral bound, new-finding severity, prior obligations, Pareto record) and a minimal-candidate query, all
decided by one pure function over measured reports. Defaults keep MG-219 and its JSON byte-identical. The branch already
holds code for this (header and source of the critique iteration, and a standalone check program); the plan keeps it
and states what the tasks must confirm or change.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on the Linux and macOS development platforms)

**Primary Dependencies**: mg_core only (orchestration, critic reports, MGL transactions); no Qt, no network

**Storage**: none new; the minimal candidate's transaction round-trips through the existing MGL transaction JSON

**Testing**: CTest `backlog.r8_106.ac01|ac02|ac03|ac05` driven by `mg_core_tests mg2379_iteration_policies_check <ac>`;
the MG-219 test `test_orch_iteration` must still pass unchanged

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: library (Qt-free core)

**Performance Goals**: the decision and collateral count are linear in findings and notes; no measurable slowdown of the
loop on the MG-219 fixture

**Constraints**: offline, deterministic, no metric or CHART input changed (decision 325), no metric registry row, no
provider call; one rng call per statement where any draw is touched (none is planned)

**Scale/Scope**: one header, one source file, one standalone check program, one CMake registration block

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | plain C++20 in mg_core; no platform code | pass |
| II Offline deterministic core | pure decision; fake providers in tests; no network | pass |
| III Modular engines | opt-in options on the existing loop; defaults unchanged | pass |
| IV Verified MIDI correctness | collateral is counted by note id over real compositions; transactions re-applied | pass |
| V Proportionate verification | four targeted ac tests plus planted faults; MG-219 test unchanged | pass |
| VI Honest quality | decisions read measured reports, never model commentary (FR-005) | pass |
| VII Provenance/licence | no data, corpora or names added | pass |
| Scope: Qt-free core | header under include/midigenesis/orchestration, linked into mg_core only | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/2379-mg-2379-extends-mg-219-critique-iteration/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/iteration-policies.md
├── checklists/requirements.md
└── tasks.md            # from /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/critique_iteration.h   # options, round fields, decision API (existing, extended)
src/orchestration/critique_iteration.cpp                  # decision, collateral, Pareto, minimal candidate, JSON
tests/core_standalone/mg2379_iteration_policies_check.cpp # ac01/ac02/ac03/ac05 check program
tests/core/CMakeLists.txt                                 # backlog.r8_106.* registrations
```

**Structure Decision**: extend the existing MG-219 module in place; no new library or target. AC-4 (MGL changes across
CLI, MCP and evolve surfaces) stays a proposed split (spec Assumptions).

## Complexity Tracking

No constitution violations.
