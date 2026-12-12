# Implementation Plan: Up-front rules arm without the repair turn

**Branch**: `feat/mg-1273-1281-evidence-arms` (ledger MG-1273) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A small Qt-free orchestration module builds the two planner arms from the existing planner request builder: `repair`
(today's first request, one repair turn carrying the rule block) and `upfront` (the rule block at the end of the first
user turn, no repair). It writes a `mg.plan.rule_arms/1` run plan with digests and the shared rule-text fingerprint,
reads the rule block back from the actual requests to prove identity, and can exercise an arm against a mock provider
(refusing any non-mock before a send).

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core (orchestration llm_song_plan, mgl lint, ai provider types)
**Testing**: `core.plan_rule_arms` (tests/core_standalone/plan_rule_arms_check.cpp, registered in tests/prompt_kit.cmake)
**Constraints**: Qt-free core; no provider contact; today's planner requests unchanged
**Scale/Scope**: ~150 lines module, ~150 lines test

## Constitution Check

| Principle | Status |
|---|---|
| Qt-free core | Pass: orchestration module, no Qt |
| Offline / no spend | Pass: plan is pure; exercise only with isMock() providers, refusal before any send |
| Test-first, planted failure | Pass: planted one-line rule change caught; planted non-mock refused with 0 sends |
| Preserve behaviour | Pass: llmPlanRequest unchanged; repair arm first request byte-identical (digest compared) |

Post-design: unchanged.

## Project Structure

```text
include/midigenesis/orchestration/plan_rule_arms.h
src/orchestration/plan_rule_arms.cpp        # picked up by the orchestration module glob at configure
tests/core_standalone/plan_rule_arms_check.cpp
tests/prompt_kit.cmake                      # core.plan_rule_arms
```

## Complexity Tracking

None.
