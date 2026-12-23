# Implementation Plan: A model refusal stops the song plan without repair (MG-1370)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The JSON song-plan answer (`ProviderResponse`) gains a `refused` flag. Its three adapters set it when the reply ended
with a refusal stop or failed with kind Refusal. `requestPlan` returns `plan.refused` at once on it, with no repair turn,
and both planner wrappers (`planWithFallback`, and `planWithStructuredFallback` for the structured path on the Claude
studio route) return that failure instead of making an offline plan. Other failures keep their announced fallback.
The existing refusal checks of the other song paths get alias names under CAP-0084.

## Technical Context

**Language**: C++20. The planner is mg_core (`src/ai/ai.cpp`, `src/ai/provider/provider.cpp`,
`src/ai/provider/structured.cpp`). Two adapters are in Qt (`src/qt/provider_factory.cpp`, `src/qt/llm.cpp`).
**Code read** (all opened):
- `include/midigenesis/ai/ai.h:56` `struct ProviderResponse { text, model, ok, error }`, `:58-64` `PlanProvider`,
  `:66-78` `MockProvider`, `:111-113` `FallbackReport` / `planWithFallback`.
- `src/ai/ai.cpp:315-346` `requestPlan`: `!resp.ok` returns at once (MG-2570), otherwise an invalid plan text gets the
  "previous reply was rejected" repair turn, which is the fail mode for a refusal answered with ok = true.
  `:348-366` `planWithFallback`: any requestPlan failure falls back to the algorithmic plan with a note.
- `src/ai/provider/provider.cpp:242-261` `ModelPlanProvider::complete`, `:54-60` `content_filter` maps to Refusal,
  `:271-279` `planWithModelFallback`.
- `src/qt/provider_factory.cpp:177-190` `ProviderChain::complete` (used by `src/gui/mainwindow.cpp:1826`, "Plan with
  local LLM and compose").
- `src/qt/llm.cpp:667-686` the compatible adapter keeps `ok = true` with the stop reason Refusal for `content_filter`;
  `:688-701` `OpenAiCompatibleProvider::complete`.
- `src/qt/claude.cpp:198-206` and `src/ai/provider/stream.cpp:293-300`: Claude refusals are already failed replies
  (`claude.refusal`, kind Refusal).
- `src/ai/provider/structured.cpp:355-372` (a refusal is never repaired) and `:477-499` `planWithStructuredFallback`:
  after a failure other than cancel it falls back to the algorithmic plan (`src/gui/mainwindow.cpp:1755`, the Claude
  studio route).
- `src/gui/panels.cpp:458-477` `JobManager::onDone`: a failed job shows its error text in the job list. Provider compose
  jobs start with `retries = 0` (`src/gui/panels.h:142`), so nothing is rerun.
- Existing refusal tests: `tests/core_standalone/llm_song_plan_check.cpp:217-229` (`core.llm_song_plan`,
  `tests/ai_song_flow.cmake:9`), `tests/core_standalone/role_fallback_check.cpp:247` (`core.role_fallback_outcomes`,
  `tests/ai_song_flow.cmake:55`), `tests/core_standalone/factory_run_check.cpp:612-628` (`core.factory_run`,
  `tests/core/CMakeLists.txt:2264`), `tests/unit/test_structured.cpp:282` (Qt test `test_structured`).
- Pattern for the new check: `tests/core_standalone/mg2570_no_resend_check.cpp` (scripted `ModelProvider`, Qt-free),
  registered at `tests/privacy_provider.cmake:137-141`.
**Constraints**: no network, no spend; mg_core stays Qt-free; no metric rows; no stored field.

## Constitution Check

- Qt-free core: the flag and the planner changes are mg_core. PASS.
- No silent fallback: a refusal is no longer quietly replaced by an offline plan; the person is told and chooses. PASS.
- No resend: a refusal sends nothing more. PASS.
- Replay: no stored field; stored plans are unchanged. PASS.
- GUI: no src/gui change (the error text already reaches the job list). PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h               ProviderResponse.refused (default false)
src/ai/ai.cpp                             requestPlan: plan.refused; planWithFallback: no offline plan after a refusal
src/ai/provider/provider.cpp              ModelPlanProvider::complete sets refused
src/ai/provider/structured.cpp            planWithStructuredFallback: Refusal -> return the failure (like cancel)
src/qt/provider_factory.cpp               ProviderChain::complete sets refused
src/qt/llm.cpp                            OpenAiCompatibleProvider::complete sets refused
tests/core_standalone/mg1370_refusal_stop_check.cpp   new (Qt-free)
tests/privacy_provider_r7.cmake           registration + alias names
```

## Phases

- Phase 0: [research.md](research.md).
- Phase 1: [data-model.md](data-model.md), [contracts/plan-refusal.md](contracts/plan-refusal.md),
  [quickstart.md](quickstart.md).

## Complexity Tracking

None. About 1.5 hours; no split. Owner ruling flagged in the Clarifications (no offline plan after a refusal).
