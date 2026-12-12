# Implementation Plan: `studio song create` accepts per-field plan values

**Branch**: `feat/mg-1258-1280-plan` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1279-mg-1279-studio-song-create-accepts-per-field-plan-values/spec.md`

## Summary

Map the repeatable option `--accept-plan-value FIELD` to the params array `accept_plan_value` (studio_core.cpp option
mapping, every value in order). `cmdSongCreate` validates the list against `orch::acceptPlanValueFields()` before
anything is saved (unknown: `studio.usage.accept_plan_value`, exit 2, field named). At the review step, after
`restoreBrief`, the MG-674 core calls decide per conflict (`planValueDecisions` over the attempt's divergences, then
`applyPlanValueDecisions` on the reviewed draft), so the generation plan carries the chosen values. The decisions go to
the flow record (`plan_value_decisions`, `accept_plan_value`) and the result (`plan.decisions`); at generate the plan is
adopted through the MG-674 overload `adoptAndStart(attempt, reviewed, accept, ...)`, which writes the decisions into the
adoption event (the revision's record). `song status` reports the recorded decisions. Fields named without a conflict
warn. A flag on a flow already past generate is refused (exit 2).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core (orchestration llm_song_plan: MG-674 decision API), mg_studio_cli (Qt-free)

**Storage**: the song workspace: flow record draft `studio.song` (JSON), adoption event `orch.llmplan.adopted`

**Testing**: new core test `core.studio_song_accept_plan_value` (mg_core_tests, mg_studio_cli), regression
`core.r6_studio_song_flow`, `cli.r6_studio_song`, the MG-674 checks

**Target Platform**: Windows x64 (of record), Linux/macOS development

**Project Type**: CLI command of the studio family

**Performance Goals**: no measurable change

**Constraints**: Qt-free, offline (mock provider), no change to the plan prompt (owner FC-039)

**Scale/Scope**: studio_core.cpp (option mapping), studio_song.cpp (flag, review, generate, status, schemas), 1 test

## Constitution Check

- Offline default, no silent fallback, no resend: PASS (no provider path changes).
- Human control / explicit approval: PASS (plan value only for an explicitly named field; brief default kept).
- Save before display: PASS (decisions written to the flow record before the command returns).
- Qt-free core and studio library: PASS.
- Test-first with planted failures: PASS (ignored flag, all-fields flag, unknown field, memory-only decision).
- Tooling C++/CMake: PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1279-mg-1279-studio-song-create-accepts-per-field-plan-values/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/studio-song-accept-plan-value.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_core.cpp            # --accept-plan-value -> params.accept_plan_value (array)
src/cli/studio/studio_song.cpp            # validation, review decisions, adoption with decisions, status, schemas
tests/cli/studio/song/accept_plan_value_check.cpp   # core.studio_song_accept_plan_value
tests/core/CMakeLists.txt                 # registration (core test)
```

**Structure Decision**: reuse the MG-674 decision API in core; the CLI only maps and records.

## Complexity Tracking

None.
