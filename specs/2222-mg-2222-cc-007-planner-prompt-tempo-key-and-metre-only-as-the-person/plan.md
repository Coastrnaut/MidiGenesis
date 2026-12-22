# Implementation Plan: Planner prompt carries tempo, key and metre only as the person set them (MG-2222)

**Branch**: `feat/r7-g001-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2222-mg-2222-cc-007-planner-prompt-tempo-key-and-metre-only-as-the-person/spec.md`

## Summary

MG-1288 already leaves unstated tempo and metre out of the planner request, and MG-1280 already reports a plan's different value
instead of adopting it. The residual is (a) a public stated-marks helper, `orch::planStatedValues(const PlanDraft&)`, that tells the
request record which of tempo, metre and key the person stated, and (b) one named test, `backlog.cap_0581.ac01`, that proves the
stated values are sent exactly (96 BPM in 7/8; also 120 and 4/4), unstated ones are absent, a prose key is sent unchanged with no
invented Key line, a plan reply's different value is not adopted, and a planted omission rule (drop a stated 120) fails. No request
byte changes, so no plan prompt version is added or changed.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core only (orchestration, composer, ai prompt grammar); no Qt, no network

**Storage**: N/A (the marks are derived, not stored)

**Testing**: CTest; one program in `mg_core_tests` (`tests/composer.cmake`)

**Target Platform**: Windows x64 of record; Linux and macOS development

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: N/A (a few string scans per request)

**Constraints**: request bytes of plan prompt versions 1 to 7 unchanged (MG-3836); Qt-free core

**Scale/Scope**: one header function, one source function, one test program

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Local-first, offline, deterministic core: pure function in mg_core, no network. Pass.
- III Modular engines and safe integrations: mock providers only; no provider call. Pass.
- IV Verified MIDI correctness: not touched. Pass.
- V Proportionate, honest verification: one named test with a planted fault. Pass.
- VI Honest quality claims: no quality claim. Pass.
- VII Provenance, privacy, license: the change narrows nothing and sends nothing new. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/2222-mg-2222-cc-007-planner-prompt-tempo-key-and-metre-only-as-the-person/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/stated-values.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/plan_editing.h   # PlanStatedValues, planStatedValues
src/orchestration/plan_editing.cpp                 # implementation
tests/core_standalone/plan_stated_values_check.cpp # backlog.cap_0581.ac01
tests/composer.cmake                               # registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # only if the core gate filter drops the test
```

**Structure Decision**: existing single-project layout; the helper sits beside `planBriefText`, which decides the same lines.

## Complexity Tracking

None.
