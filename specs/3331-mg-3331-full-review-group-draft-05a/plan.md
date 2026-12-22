# Implementation Plan: MG-3331 Control response at a fixed seed

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio plan response` edits one control of a plan to two values with `rewrite::planSet`, compiles both at one seed through the
same path as `studio plan diff` (`orch::wb::loadPlan`), and compares the two songs track by track and bar by bar. It gives each
track one status. The reasons come from the plan's arrangement cells and the engine registry. It writes nothing. About 4 h, so
three splits are proposed (spec Assumptions).

## Technical Context

**Language/Version**: C++20. The comparison goes in mg_core (src/mgl), which is Qt-free. The command goes in src/cli/studio.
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

**Generated files that change**: command-catalog.md and interface-index.json (the new row).

## Constitution Check

- Qt-free core: PASS.
- Offline: PASS.
- Nothing written, so stored projects replay unchanged: PASS (SC-003).
- No metric registry row: none is needed. Notes per beat and mean velocity are fields of this report only.
- GUI: MG-3331c, a split for the studio window slot.

## Design

1. **Core** (new include/midigenesis/mgl/plan_response.h and src/mgl/plan_response.cpp, namespace `mg::mgl`):
   - `ResponseInput {plan text, PlanParam, from, to, optional section, seed, const Composition* current}`.
   - `Result<ResponseReport> controlResponse(const ResponseInput&, const LoadFn&, const EngineParamFn&)`. LoadFn compiles a
     plan text at a seed and returns the song and its arrangement. EngineParamFn returns the ParamSpec of an engine and a
     name, or none. The CLI passes adapters around `orch::wb::loadPlan` and the generator registry. Both seams let the check
     program plant a failing compile or an engine with a whole-number parameter.
   - For every track and both values, give the requested value and the effective value from the edited sections' cells:
     energyStart and energyEnd for energy, density for density, and params[P] otherwise. Where they differ, name the step:
     `override`, `ramp` (the start and end differ) or `truncated`.
     The CLI passes `orch::wb::loadPlan`. The core stays free of the orchestration layer, and tests can plant a loader.
   - The steps:
     1. Run `planSet` for A and for B, and keep both `changed` lists. FR-006 requires that they differ only in the control's
        lines.
     2. Compile both. A failure gives `unavailable` with the diagnostics and the value that failed.
     3. Match tracks by name. A track present at only one value is `added` or `removed`.
     4. For each track and bar, count notes added and removed (multiset of start, pitch, length), the mean velocity, notes per
        beat, articulation changes and `at_limit` notes (velocity 1 or 127). A bar is `no_notes` when both sides are empty.
     5. Give each track one status, in the order of precedence:
        - `inactive`: the cells' engine has no ParamSpec named P (registry info), and the track's notes are identical. When
          the notes differ although there is no ParamSpec, the status is `changed`, because an engine-independent path such as
          the MG-894 velocity ramp moved them.
        - `overridden`: a cell of the track inside the edited sections already holds P explicitly. That is `cell.params[P]`,
          or for density `cell.density`, set by the track or by its IN block. The track's notes are identical. The override is
          named by section, track, parameter, value and source (track or IN block).
        - `rounded`: the ParamSpec is integer or truncated, and floor(A) equals floor(B). The step is `truncated`
          (`mgl.sem.param_truncated`).
        - `changed`: any bar differs.
        - `unchanged_at_seed`: everything else.
   - The arrangement check: both songs have the same section names and bar spans, and the same track names apart from the
     swing probe track.

2. **Command** (new src/cli/studio/studio_plan_response.cpp, `addPlanResponseCommand`, declared in studio_core.h and registered
   in studio_commands.cpp next to the plan rows):
   - `--mgl`, `--param`, `--from`, `--to`, `--section`, `--seed` and `--input`/`--project`, read the same way as the plan
     rows read them;
   - the ranges follow cmdPlanSet (0..1, and 0..2 for velocity). A value out of range is refused with `studio.usage.value`
     before any compile, and the message names the requested value and the range;
   - equal from and to: `studio.usage.same_value`;
   - an unknown param: `studio.usage.param`;
   - the reply is `mg.plan.response/1`, side effect `read`, base revision optional, exit codes {0,1,2,3,4,5,7}.

## Project Structure

```text
include/midigenesis/mgl/plan_response.h, src/mgl/plan_response.cpp (new)
src/cli/studio/studio_plan_response.cpp (new), studio_core.h, studio_commands.cpp
tests/core_standalone/plan_response_check.cpp (new), tests/core/CMakeLists.txt
tests/cli/studio/plan/plan_response_cli.cmake (new), registered in tests/cli/CMakeLists.txt
```
