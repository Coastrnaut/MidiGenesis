# Implementation Plan: Leave tempo and metre unset in the plan request unless stated

**Branch**: `feat/w1-g001-provider` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`orch::planBriefText` (the brief text the plan request carries and the started session stores) writes the Tempo and
Metre lines only when the musician stated them. A value marked unchosen by the MG-1982 marks (`PlanDefaults.tempo`,
`.metre`, set by `planDraftFromBrief`) is left out while the plan decides unchosen values (`PlanDefaults.planDecides`,
MG-1280 amendment 001). The registered-run client (`planDecides = false`) keeps every byte. The plan diagnostics
(translation rows) are unchanged.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (orchestration, composer brief)
**Storage**: none
**Testing**: `backlog.cap_0002.ac01_leave_tempo_metre_unset_unless_state` (mg_core_tests) plus the existing plan
checks (core.plan_editing, core.prompt_kit_plan, core.composer_brief, core.llm_song_plan*)
**Target Platform**: all three platforms
**Project Type**: core library change
**Constraints**: Qt-free core; registered request bytes unchanged
**Scale/Scope**: one function, one test

## Constitution Check

- Principle II (offline, deterministic, Qt-free core): pass; text change in mg_core.
- Principle VI (honest quality): pass; the request no longer asserts a value the musician did not ask for.
- Principle VII (privacy, minimized payload): pass; the payload is smaller, never larger.

Re-check after design: pass.

## Project Structure

```text
src/orchestration/plan_editing.cpp                  # planBriefText rule
include/midigenesis/orchestration/plan_editing.h    # comment on planBriefText
tests/core_standalone/plan_unstated_tempo_check.cpp # new
tests/composer_controls.cmake                       # registration (beside the other plan checks)
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/plan-brief-text.md](contracts/plan-brief-text.md),
[quickstart.md](quickstart.md)
