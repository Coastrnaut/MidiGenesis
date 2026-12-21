# Implementation Plan: See what an interrupted run left, and trace a failed run to its step and role

**Branch**: `feat/g-task-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2538-mg-2538-extends-mg-494-resume-retry-routing/spec.md`

## Summary

A read-only function builds the trace from the stored attempts, journal entries, candidates, decisions and tool-loop records. `info`
reports the interrupted state and its drafts, and with `--trace` the steps. The guide gets one table of the two retry rules, compared
with both rules by a check. Existing behaviour gets named checks.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MG-331 session record, MG-338..341 request journal, MG-372 retry policy, MG-494 tool loops, MG-1134 records

**Storage**: song workspace, read only

**Testing**: CTest `backlog.r8_265.ac01_interrupted_info`, `backlog.r8_265.ac02_retry_rules`, `backlog.r8_265.ac03_run_trace` (criteria
3, 4 and 5, and the trace and first-copy parts of 1); existing `resume_routing` tests

**Target Platform**: Windows, Linux, macOS

**Project Type**: library and command line

**Performance Goals**: each stored request is read once

**Constraints**: mg_core stays Qt-free; the keys that `info` had stay as they are

**Scale/Scope**: one new source file, one option, one table

## Constitution Check

- **I Native toolchains**: C++ and CMake. PASS.
- **II Local-first, deterministic core**: same records give the same trace. PASS.
- **III Safe optional integrations**: nothing is sent or decided; mocks only. PASS.
- **IV MIDI correctness**: not touched. PASS.
- **V Proportionate, honest verification**: tables written by hand, planted wrong tables. PASS.
- **VI No unsupported claims**: a finished loop is not called recovery. PASS.
- **VII Privacy**: ids, roles and states; no request or answer text. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2538-mg-2538-extends-mg-494-resume-retry-routing/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/run-trace.md
|-- checklists/requirements.md, checklists/trace.md
`-- evidence/run.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/run_trace.h, src/orchestration/run_trace.cpp   trace
src/cli_ws/ws_cli.cpp                                    interrupted state, --trace
docs/guides/ai-composer.md, docs/cli/README.md           table, option
tests/core_standalone/run_trace_check.cpp                trace and retry table
tests/cli/interrupted_info.cmake                         the three sessions
tests/task_runs.cmake                                    registration
```

**Structure Decision**: beside the resume overview (MG-494), whose answer stays unchanged.
