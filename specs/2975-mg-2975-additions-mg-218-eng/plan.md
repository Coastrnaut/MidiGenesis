# Implementation Plan: The coordinator holds its windows, refusals and limits

**Branch**: `feat/g-task-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2975-mg-2975-additions-mg-218-eng/spec.md`

## Summary

One Qt-free check program with three modes, one per acceptance criterion. Each mode has a judge that returns the first
broken rule; the judge reads the real session and then planted ones. Product code changes only if a judge finds a gap.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: the coordinator (MG-218), the specialists (MG-614), the composition state (MG-201)

**Storage**: none

**Testing**: CTest `backlog.mg_2975.ac01_proposal_windows`, `backlog.mg_2975.ac02_invalid_proposals`,
`backlog.mg_2975.ac03_limits_and_stop`

**Target Platform**: Windows, Linux, macOS

**Project Type**: library checks

**Performance Goals**: none

**Constraints**: mg_core stays Qt-free; no waiting by time in the stop check, only by signals

**Scale/Scope**: one test source

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: offline sessions, fixed seeds. PASS.
- **III Safe optional integrations**: a scripted stand-in, no network; limits are proven. PASS.
- **IV MIDI correctness**: untouched. PASS.
- **V Proportionate, honest verification**: named tests with planted faults. PASS.
- **VI No unsupported claims**: the stand-in is labelled a mock. PASS.
- **VII Privacy**: nothing leaves the machine. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2975-mg-2975-additions-mg-218-eng/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/session-limits.md
|-- checklists/requirements.md, checklists/limits.md
`-- evidence/run.md
```

### Source Code (repository root)

```text
tests/core_standalone/coordinator_limits_check.cpp   modes windows, invalid, limits
tests/task_runs.cmake                                registration
```

**Structure Decision**: a core check, because the Qt suite of MG-218 does not run in the Qt-free build.
