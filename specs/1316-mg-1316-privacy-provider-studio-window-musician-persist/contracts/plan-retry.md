# Contract: retry of a rate-limited plan request (MG-1316)

## mg_core (include/midigenesis/orchestration/llm_song_plan.h)

```cpp
// The person's retry of the newest plan attempt when it ended rate limited. Records one new attempt (turn 1, retryOf,
// kind "retry") before returning its request; the caller sends it once. Nothing is sent here.
// Errors: orch.llmplan.not_rate_limited (not the newest attempt, or not provider_failed/rate_limited),
// orch.llmplan.retry_provider (other provider label or model; the message names both),
// orch.llmplan.retry_changed (the rebuilt request's digest differs from the failed attempt's first request),
// ws.service.read_only, ws.store.*.
Result<PlanAsk> retryRateLimited(std::string_view failedAttempt, const PlanDraft& base, const PlanProviderLabel& who,
                                 int maxTokens = kDefaultLlmPlanMaxTokens);
```

`PlanAttemptView::retryOf` names the failed attempt for a retry attempt.

## Studio window (src/gui/ai_song_flow.h)

- `bool AiSongFlow::retryAvailable() const` — a song is open, nothing is in flight and the newest attempt is
  provider_failed/rate_limited.
- slot `bool AiSongFlow::retryPlanStep()` — no brief save, no Brief tab read; sends at most one request.
- `AiSongFlowPanel`: button "Retry this step", object name `aiSongRetry`, accessible name "Retry the rate-limited plan
  request", visible only when `retryAvailable()`.
- Rate-limited status text: "The plan request was rate limited by <provider>. Nothing is sent automatically. Retry this
  step sends the same request once; Continue offline uses the built-in planner."

## Invariants (checked by backlog.cap_0030.ac01_retry_rate_limited_stage_only_reques)

- provider calls: 1 after the failure, 1 after any wait or refresh, 2 after one press;
- second request digest == first request digest; same brief hash;
- brief checkpoint drafts and stored plan events other than the new attempt: unchanged;
- a non-rate-limited failure: `retryAvailable()` false and `retryRateLimited` refuses.
