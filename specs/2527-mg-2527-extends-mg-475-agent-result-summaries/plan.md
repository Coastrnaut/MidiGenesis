# Implementation Plan: Bar comment markers and earlier decisions in the result summary (MG-2527)

**Branch**: `feat/r7-g132-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2527-mg-2527-extends-mg-475-agent-result-summaries/spec.md`

## Summary

`buildResultSummary` (MG-475) keeps every patch decision per candidate (not only the newest), reads each candidate's
latest MG-503 annotation and the rebase map it already builds, and fills four new fields of `OutputLine`: the note, its
bar list, the earlier decisions and the superseded original with its newest decision. `OutputLine::text()` appends them
only when present, so MG-475 text stays byte-identical otherwise. A pure helper `barMarkers(note)` parses "bar N" /
"bars N-M". One Qt-free check program with two planted modes.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang CI)

**Primary Dependencies**: mg_core only (orchestration: result_summaries, candidate_annotations, guided_mode)

**Storage**: none written; reads decision, annotation and rebase events

**Testing**: CTest; program `result_summary_context_check` (modes bars, bars-planted, decisions, decisions-planted) in `mg_core_tests`; tests `backlog.r8_254.ac01`, `backlog.r8_254.ac02` (+ `_planted`, WILL_FAIL)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: desktop application plus Qt-free core library

**Performance Goals**: each test under 30 s; NFR-002 of MG-475 unchanged (one extra annotation read per candidate)

**Constraints**: MG-475 text byte-identical for lines without the new context; outcomes and counts unchanged

**Scale/Scope**: 5 fields, 1 helper, 1 check program, 4 tests

## Constitution Check

- II Offline deterministic core: offline, Qt-free, stores nothing, no provider. PASS.
- Preserve historical outputs: appended text only when new context exists; MG-475 tests unchanged. PASS.
- Person in control: the person's own notes and decisions are quoted, never generated. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2527-mg-2527-extends-mg-475-agent-result-summaries/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/summary-context.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/result_summaries.h   # EarlierDecision, new OutputLine fields, barMarkers
src/orchestration/result_summaries.cpp                 # fill fields; text() appends
tests/core_standalone/result_summary_context_check.cpp # new check
tests/agent_insight.cmake                              # registers the four tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # four rows
```

**Structure Decision**: extend the existing MG-475 unit; no new module.

## Complexity Tracking

None.
