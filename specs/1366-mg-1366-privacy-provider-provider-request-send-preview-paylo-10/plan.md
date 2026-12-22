# Implementation Plan: Empty and cut-off replies are provider failures (MG-1366)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One change in `normalizeResponse` (`src/ai/provider/resilience.cpp:147-175`, declared `include/midigenesis/ai/resilience.h`),
which the Claude, batch and compatible adapters already call (`src/qt/claude.cpp:360,383`, `src/qt/claude_batch.cpp:61`,
`src/qt/llm.cpp:685`):

1. **Empty**: `r.ok`, stop None / EndTurn / StopSequence, no non-blank text, no tool calls → failure
   `makeFailure(FailureKind::MalformedResponse, "response.empty", "the provider returned an empty answer", 200)`, usage kept.
   Refusal stays as it is (its own stop reason).
2. **Cut off with text**: `r.ok`, stop MaxTokens, non-blank text, no tool calls → failure `response.truncated`
   (`FailureKind::LimitExceeded`, status 200, the MG-1293 usage wording), the text moved to a new
   `StructuredResponse::truncatedText` (`include/midigenesis/ai/provider.h:157`, never serialised to a provider).

Two passed callers read cut-off replies as successes and must keep their behaviour and codes (conflict, recorded):

- MG-1128 plan continuation (`src/orchestration/llm_song_plan.cpp:852-866`): `canContinue` also accepts
  `!reply.ok && reply.failure.code == "response.truncated" && !reply.truncatedText.empty()`, continuing from
  `truncatedText`; `planStopCode` (:766) maps that failure to `kPlanStopMaxTokens` as before.
- Long plan outline (`src/orchestration/long_plan.cpp:86-96`): a `response.truncated` failure gives `truncatedReason`
  (as the old MaxTokens success did), not `kOutlineStopSendFailed`.

Journals and stored runs hold responses after normalisation; replay (`toolloop.cpp:86-89` `savedResponse`) does not
normalise again. AC-2 is the existing reference guard (MG-2153); only a test name is added.

## Technical Context

**Language/Version**: C++20. **Primary Dependencies**: mg_core. **Storage**: none. **Testing**:
`length_stop_reason_check` (`tests/ai/length_stop_reason_check.cpp`, `tests/core/CMakeLists.txt:2183-2188`) gains the
planted replies; `plan_continuation_check` (`tests/core_standalone/plan_continuation_check.cpp`) gains a case where the
cut-off reply arrives normalised; `reference_guard_check` (tests/analysis/CMakeLists.txt:264-270) for AC-2.
**Constraints**: scripted replies only. **Scale/Scope**: about 1.5 h.

## Constitution Check

- Qt-free core: all changes in mg_core. PASS.
- Honest results: an empty or half answer is never presented as an answer. PASS.
- Replay: recorded responses are not normalised again; MG-1128 and long-plan codes kept. PASS.
- No metric rows, no GUI. PASS.

Post-design: PASS.

## Project Structure

```text
src/ai/provider/resilience.cpp, include/midigenesis/ai/provider.h
src/orchestration/llm_song_plan.cpp, src/orchestration/long_plan.cpp
tests/ai/length_stop_reason_check.cpp, tests/core_standalone/plan_continuation_check.cpp
tests/core/CMakeLists.txt, tests/analysis/CMakeLists.txt (registrations)
```

## Complexity Tracking

Touches two passed features (MG-1128, long plan) only to keep their codes; listed for a ruling.
