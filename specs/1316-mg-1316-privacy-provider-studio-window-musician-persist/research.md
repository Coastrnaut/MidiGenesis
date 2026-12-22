# Research: MG-1316

## R1 New attempt, not a new turn

- **Decision**: the retry is a new plan attempt linked by `retryOf`.
- **Rationale**: `receive` refuses a finished ask (`orch.llmplan.state`, llm_song_plan.h:372); a finished attempt's
  stored result stays as it was (spec Clarification 1); `history()` folds per attempt id (llm_song_plan.cpp:1112).
- **Alternatives**: appending a turn to the failed attempt (rewrites a finished record; rejected).

## R2 How "the same request" is proven

- **Decision**: rebuild the request as `begin` does and compare its digest with the failed attempt's first digest
  (`provenance.requestDigests[0]`, read by `history()` from the request event or the result's provenance).
- **Rationale**: the request event stores only the digest (raw request bytes are not kept); the digest is the record of
  what was sent. Any change in brief, base, model, output limit or prompt options (batch P MG-1965) changes the digest
  and is refused with nothing sent.
- **Alternatives**: storing the request bytes (new stored data, against "store hashes, not raw text").

## R3 The brief is not saved again

- **Decision**: the retry never calls `composer::saveForDispatch`; the base is `base_` (same session) or rebuilt from the
  stored brief draft whose hash must equal the failed attempt's `briefHash`.
- **Rationale**: `saveForDispatch` writes a new checkpoint draft on every call (brief.h:146-152), which would change the
  song's brief records (SC-003).

## R4 Detecting "rate limited"

- **Decision**: `status == ProviderFailed && failureKind == "rate_limited"` from `history()`.
- **Rationale**: the planner stores `ai::failureKindName(reply.failure.kind)` (llm_song_plan.cpp:897); `rate_limited`
  is the name of `FailureKind::RateLimited` (provider.h:142).

## R5 Planted skip-the-step flow

- **Decision**: the Qt-free check drives three planted flows through the same counting scripted provider: (a) "retry"
  that calls `saveForDispatch` and `begin` with a Brief-tab edit (brief records change, digest differs), (b) a flow that
  sends at failure time without a press (2 sends before the press), (c) a flow that sends twice per press; each is
  rejected by the same assertions that pass for `retryRateLimited`.
