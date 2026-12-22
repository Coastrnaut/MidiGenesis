# Implementation Plan: Section lengths on the plan screen after a detach (MG-2441)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2441-mg-2441-extends-mg-328-mgl-bridge/spec.md`

## Summary

`planViewOf` (MG-328) of a detached plan lists plan sections whose song section (same name) has another bar count and
gives an updated plan text with those lengths; `studio plan show` prints both when present. Read only.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (workspace plan bridge, mgl format and semantic check); mg_studio_cli (plan show)

**Storage**: none new (reads the revision envelope)

**Testing**: new ctest `backlog.r8_168.ac01` (program `studio_plan_section_lengths_mg2441_check`, mg_studio_cli + mg_core);
regressions `core.workspace_plan_bridge_standalone`, `core.r6_studio_plan_apply`, cli/studio suites per cycle-time rule 2

**Target Platform**: Windows x64 of record; Linux, macOS dev

**Project Type**: library + CLI

**Performance Goals**: one format and one semantic check per detached view with differences; negligible

**Constraints**: read only (no commit), Qt-free core, offline, output byte-identical when nothing differs

**Scale/Scope**: plan_bridge.h/.cpp, studio_plan.cpp (cmdPlanShow only), one test program and its registration

## Constitution Check

- II Local-first, offline, deterministic core: core change, no Qt, no network. PASS
- Studio 2.0 durable composition and human control: no recompile over hand edits; nothing stored; explicit compile
  stays the only way back to attached. PASS
- V Proportionate verification: one feature test with a planted fault plus existing plan suites. PASS
- VI Honest claims: the MCP and Qt screens are named as a follow-up, not claimed. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2441-mg-2441-extends-mg-328-mgl-bridge/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/plan-show-section-lengths.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/plan_bridge.h   SectionLength, PlanView::sectionLengths, PlanView::updatedPlanText
src/workspace/plan_bridge.cpp                 planViewOf fills them for detached plans
src/cli/studio/studio_plan.cpp                cmdPlanShow prints section_lengths and updated_plan_text when non-empty
tests/cli/studio/plan/studio_plan_section_lengths_mg2441_check.cpp   backlog.r8_168.ac01
tests/core/CMakeLists.txt                     registration beside core.r6_studio_plan_apply
tests/governance/gate_core_step/core-step-dropped-tests.tsv           row if the core filter drops it
```

**Structure Decision**: single project; the CLI change is one function (slot 3 owns other studio files).

## Design

1. `planViewOf(e)`: after the MG-328 fields, when `e.planState == Detached && e.plan`: for each `SectionStmt s` of the
   plan, find the first `e.score.sections` entry with `label == s.name`; if its `bars != s.bars` add
   `{s.name, s.bars, song.bars}`. If any: copy the plan, set those bars, `validateSemantics`; when ok,
   `formatText` the copy into `updatedPlanText`.
2. `cmdPlanShow`: when `sectionLengths` is non-empty add `section_lengths` = array of
   `{section, plan_bars, song_bars}` and, when not empty, `updated_plan_text`.
3. No change to envelopes, commits or other callers (they ignore the new fields).

## Complexity Tracking

None.
