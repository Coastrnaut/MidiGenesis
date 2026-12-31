# Implementation Plan: MG-3331 Control response at a fixed seed

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio plan response` edits one control of a plan to two values with `rewrite::planSet`, compiles both at one seed through the
same path as `studio plan diff` (`orch::wb::loadPlan`), and compares the two songs track by track and bar by bar. It gives each
track a result and, apart from it, its causes. The causes come from the plan's arrangement cells and the engine registry. It writes nothing. About 4 h.
One split is left, the studio window view MG-3331c (spec Assumptions).

## Technical Context

**Language/Version**: C++20. The comparison goes in mg_core (src/mgl), which is Qt-free. The command goes in src/cli/studio/studio_plan.cpp.
**Files read**:
- src/cli/studio/studio_plan.cpp:
  - cmdPlanDiff, line 317;
  - checkedPlan, line 156;
  - preview, line 272, which calls `orch::wb::loadPlan(text, seed, &head score)`;
  - seedOf, line 294 (default 1).
- src/cli/studio/studio_music_inputs.cpp:317: cmdPlanSet, with the value ranges 0..1 and 0..2 for velocity.
- include/midigenesis/mgl/plan_rewrite.h:42-64: PlanParam, PlanSetOptions (section, probe) and PlanSet.changed (the changed
  lines).
- src/mgl/arrangement.cpp:
  - lines 216-224: engineInfo and hasParam, used to find an engine's ParamSpec;
  - lines 314-330: the range, integer and truncated checks (MG-653);
  - lines 427-440: how a cell's engine, density, params (track params, then the IN block's params) and section energy are
    resolved.
- include/midigenesis/mgl/arrangement.h:65-76: ArrangementCell {track, section, engine, density, params, variation, energyStart,
  energyEnd}.
- include/midigenesis/core/score.h:52-58: Track {name, role, engine, notes}.

**Testing**:
- a Qt-free check program, tests/core_standalone/plan_response_check.cpp;
- the CLI cases in tests/cli/studio/plan/plan_response_cli.cmake.

**Generated files that change**: command-catalog.md, cli-reference.md and interface-index.json (the new row). By hand: one row in
tests/cli/studio/parity/parity-map.json and in docs/cli/README.md.

## Constitution Check

- Qt-free core: PASS.
- Offline: PASS.
- Nothing written, so stored projects replay unchanged: PASS (SC-003).
- No metric registry row: none is needed. Notes per quarter note and mean velocity are fields of this report only.
- GUI: MG-3331c, a split for the studio window slot.

## Design

1. **Core** (new include/midigenesis/mgl/plan_response.h and src/mgl/plan_response.cpp, namespace `mg::mgl`):
   - `controlResponse(ResponseInput, LoadFn, EngineParamFn)`. LoadFn makes a song from a plan text at a seed; EngineParamFn gives
     the ParamSpec of an engine and a name, or none. Both let the check program plant a song or an engine; the CLI passes
     `orch::wb::loadPlan` and the engine registry. The core stays free of the orchestration layer.
   - Steps:
     1. Refuse a value outside the range, equal values, an unknown section, a section with a control that has none, and a control
        that changes no line (the two `planSet` texts are equal).
     2. Give the lines in which the two texts differ, and check that they differ in the control's value only.
     3. Make both songs. A failure gives `unavailable` with its reason and the value that failed.
     4. Match tracks by name. Per bar, pair notes of the same start and pitch, equal ones first; count added, removed,
        length_changed, velocity_changed and articulation_changed; the mean velocity change of the pairs; mean velocities; notes
        per quarter note; notes at velocity 1 or 127.
     5. The result is `changed` when a count is not 0, the controllers differ, or the track is in one song only.
     6. Apart from it, the causes from the two arrangements' cells of the sections that were set. The part's own value (the
        cell's DENSITY, or its PARAM of that name) that stays while the control moves is `overridden`; no ParamSpec is
        `inactive` (never asked for DENSITY); no value is `not_set`; one value for both after the ParamSpec's range and rounding
        is `rounded`; else `unchanged_at_seed`. Beside `changed` only `overridden` is kept.

2. **Command**: a row in src/cli/studio/studio_plan.cpp (not a new file: it uses that file's plan check, lint, guard and seed, so
   the songs are made exactly as `plan diff` makes them). Codes as in contracts/plan-response.md; side effect `read`, base
   revision optional, exit codes {0,1,2,3,4,5,7}.

## Project Structure

```text
include/midigenesis/mgl/plan_response.h, src/mgl/plan_response.cpp (new)
src/cli/studio/studio_plan.cpp (one row)
tests/core_standalone/plan_response_check.cpp (new), tests/core/CMakeLists.txt
tests/cli/studio/plan/plan_response_cli.cmake (new), registered in tests/cli/CMakeLists.txt
```
