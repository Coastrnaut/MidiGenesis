# Implementation Plan: Retry only the rate-limited plan request (MG-1316)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Today (read on main): `AiSongFlow::askForPlan` (src/gui/ai_song_flow.cpp:161) saves the brief from the Brief tab
(`composer::saveForDispatch`, :177, a new checkpoint draft every time), builds `base_` from it, calls
`SongSessionPlanner::begin` (:193, a write-ahead `plan.llm.request` event, src/orchestration/llm_song_plan.cpp:813 and
`recordRequest` :787) and sends once (`sendAsync`, :207). A provider failure is stored as `provider_failed` with
`failureKind = failureKindName(reply.failure.kind)` (llm_song_plan.cpp:897, `rate_limited` for a 429) and shown through
`announceFallback` (ai_song_flow.cpp:274-275, :85). Provider-level automatic retries are off in the studio (the
connection sets `maxRateLimitRetries` to 0, src/gui/ai_connection.cpp:290-294). The only way on is "Ask for a new plan"
(`newPlan_`, :668, :687), which runs `askForPlan` again.

Plan:

1. Qt-free, orchestration: `SongSessionPlanner::retryRateLimited(std::string_view failedAttempt, const PlanDraft& base,
   const PlanProviderLabel& who, int maxTokens)` returns a `PlanAsk` for a new attempt. It reads `history()`, refuses
   unless `failedAttempt` is the newest attempt, its status is `ProviderFailed` and its `failureKind` is `rate_limited`
   (`orch.llmplan.not_rate_limited`); refuses a different provider label or model (`orch.llmplan.retry_provider`, both
   labels in the message); builds the request exactly as `begin` does and refuses when its digest differs from the
   failed attempt's first request digest (`orch.llmplan.retry_changed`; nothing recorded, nothing sent); otherwise
   records the request event with `retryOf = failedAttempt` and `kind = "retry"` and returns the ask. `PlanAttemptView`
   gains `retryOf` (read from the attempt's first request event; empty on every older attempt).
2. Studio window: `AiSongFlow` gains `retryAvailable()` (newest attempt rate limited, nothing in flight, a song open)
   and the slot `retryPlanStep()`: no `saveForDispatch`, no Brief tab read. The base is `base_` when the flow holds the
   failed attempt's base; after a reopen it is rebuilt from the stored brief (`repairBase`, :291) and accepted only if
   the stored brief's hash equals the failed attempt's brief hash (the digest check is the final guard). It then calls
   `retryRateLimited`, sets `ask_`/`inFlight_` and sends once through `sendAsync`, then `onReply` as for every plan
   request. `showOutcome` (:268-270) gives the rate-limited case its own text (FR-008). `AiSongFlowPanel` gains the
   button `retry_` ("Retry this step", object name `aiSongRetry`) beside `offline_` (:665-679), visible when
   `retryAvailable()` (refresh, :788-813).

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core orchestration (llm_song_plan), mg_core ai (`ai::ScriptedModelProvider`,
`ai::makeFailure(FailureKind::RateLimited, ...)`, include/midigenesis/ai/provider.h:154, :213), mg_gui (AiSongFlow,
AiSongFlowPanel)
**Storage**: the song's event store (`plan.llm.request` gains optional `retryOf` and `kind = "retry"`; readers that do
not know them ignore them)
**Testing**: Qt-free program `plan_retry_check` (tests/core_standalone/plan_retry_check.cpp) registered in
tests/ai_song_flow.cmake as `backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques`; GUI slot
`retryRateLimitedPlanStep` in tests/gui/test_ai_song_flow.cpp with a hand alias in tests/qt/CMakeLists.txt; regressions
`core.llm_song_plan`, `core.ai_song_flow`, `test_ai_song_flow`
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core
**Constraints**: zero network in tests; mocks never count as real models; no automatic resend; no silent switch of
provider or key; write-ahead request record before every send; mg_core Qt-free
**Scale/Scope**: about 60 lines in orchestration, 60 in gui; one Qt-free check and one GUI slot

## Constitution Check

- Qt-free core: the retry rule and its refusals are in mg_core orchestration; only the button and slot are in mg_gui. PASS
- Offline default, no silent fallback or switch, no automatic resend: one send per press, same provider label, nothing on
  reopen. PASS
- Save before request: the retry request is recorded before it is sent (same `recordRequest`). PASS
- Consent, budget, privacy: the retry sends through the connection's provider chain like every plan request. PASS
- Tests offline with scripted providers. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/llm_song_plan.h  # retryRateLimited; PlanAttemptView::retryOf; error codes in the comment
src/orchestration/llm_song_plan.cpp                # retryRateLimited; recordRequest takes retryOf; history reads it
src/gui/ai_song_flow.h, src/gui/ai_song_flow.cpp   # retryAvailable, retryPlanStep, rate-limited status text, retry_ button
tests/core_standalone/plan_retry_check.cpp         # new
tests/ai_song_flow.cmake                           # registration
tests/gui/test_ai_song_flow.cpp                    # new slot retryRateLimitedPlanStep
tests/qt/CMakeLists.txt                            # alias test_ai_song_flow_retry_rate_limited
```

**Shared with**: include/midigenesis/orchestration/llm_song_plan.h and src/orchestration/llm_song_plan.cpp are also
edited by batch P (integ/w1-batch-p): MG-1961 (`stageRefusedFix`, `plan.llm.fix_staged`) and MG-1965
(`PlanPromptOptions::markDefaults`, `defaultsMarked` on the request event). This plan adds a separate member function and
one optional field to `recordRequest`'s payload; it reuses `begin`'s request building, so MG-1965's options give the
retry the same bytes as the failed request (the digest check proves it). src/gui/ai_song_flow.cpp is touched by neither
slot 8 nor batch P. tests/gui/test_ai_song_flow.cpp is shared with every AI-song-flow feature (append-only slot).
Names checked against slot 8, batch P and MG-1315/1317/1318/1339: none reused.

## Splits

- **Role-stage retry (proposed new id, group R7-G025)**: retry a rate-limited AI role of the Generate step only, without
  re-running the other roles; today a role falls back offline on provider failure (orchestration role fallback), so it
  needs a change to the coordinator's fallback rule and its own spec.

## Complexity Tracking

None.
