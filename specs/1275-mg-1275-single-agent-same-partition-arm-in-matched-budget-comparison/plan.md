# Implementation Plan: single-agent arm on the same partition and budget (MG-1275)

**Branch**: `feat/g-album-runs` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free unit `include/midigenesis/orchestration/matched_budget_arms.h` / `src/orchestration/matched_budget_arms.cpp` plans the two arms
(`planMatchedArms(roles, limits)`) as JSON and checks a plan (`checkMatchedArms(plan)`). Tool lists come from `orch::roleToolNames`.
Nothing runs; no provider type is used.

## Technical Context

**Language/Version**: C++20, mg_core (orchestration), no Qt, no network

**Testing**: `core.matched_budget_arms` (new `tests/core_standalone/matched_budget_arms_check.cpp`, tests/ai_song_flow.cmake): synthetic
role lists; both arms equal; one agent; five planted mismatches refused with their codes; refusals of bad input.

**Constraints**: plan and check only; 0 provider calls

## Constitution Check

| Rule | Result |
|---|---|
| II Qt-free core | Pass |
| Offline default, no paid run | Pass: no provider in the unit |
| V Honest verification | Pass: planted plans refused |

Re-checked after design: no change.

## Design

- `ArmLimits {maxSteps, providerCallsPerSession, providerCallsPerRole, outputTokensPerSession, toolTurnsPerRole}`.
- Plan JSON: `{offline: true, provider: null, provider_calls: 0, arms: [{id: multi_agent|single_agent, agents, parts: [{role, tools}],
  limits}]}`.
- Check codes: `orch.arms.partition_differs`, `orch.arms.tools_differ`, `orch.arms.budget_differs`, `orch.arms.agents`,
  `orch.arms.not_offline`, `orch.arms.bad_plan`; planning codes `orch.arms.unknown_role`, `orch.arms.empty`, `orch.arms.repeated_role`,
  `orch.arms.bad_limits`.
