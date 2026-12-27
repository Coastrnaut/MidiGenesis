# Research: MG-1299

## R1 Where can an automatic resend happen?
- Decision: at `ai::decideRetry` (the single resend decision of the provider loop) and in a host that would call a
  send again. The check asserts `decideRetry(resilientRetryPolicy(), f, 0, w).retry == false` for the length-stop
  failure for w in {0, 1000, 60000} ms (60000 = `maxRetryWaitMs` default) and counts calls on a scripted mock.
- Rationale: `RetryPolicy::retryOn` admits only kinds with `isAutoResendable` (rate limits); a length stop is
  LimitExceeded and was charged, so a resend would charge twice.
- Alternatives: a core timer guard - nothing in the core schedules sends, so there is nothing to guard.

## R2 Scripted length stop
- Decision: `StructuredResponse{ok=true, stopReason=MaxTokens, stopReasonRaw="length", text="", usage{reported=true,
  outputTokens=8192, reasoningTokens=8128, reasoningReported=true}}` passed through `normalizeResponse`; its failure
  message then contains "8128 of the 8192 output tokens were reasoning tokens" (MG-1293).
- Rationale: the acceptance's 8128 reasoning tokens; exercises the real message builder.

## R3 Retry record
- Decision: a `revision.dispatch` with optional `retryOf` (event id of the failed `revision.result`) on the same
  request; retries = dispatches carrying `retryOf`; limit 3.
- Rationale: `readAll` folds events in order, so no new state is needed; MG-372 treats each retry as a new attempt.
- Alternatives: a new request per retry (MG-1297's revise) - loses the "same saved request" property.

## R4 Reason text
- Decision: `ProviderFailure.message` (product-written, never prompts or bodies per provider.h:149) passed through
  `ai::redactText(msg, PrivacyPolicy{})` and `text::cutBetweenLetters(…, 500)`.

## R5 Plant
- Decision: a planted host loop in the check that, on a LimitExceeded failure, waits `backoffDelayMs(policy, 0)` on the
  scripted clock and sends again through `beginRevisionRetry` without a click; the independent counter sees 2 calls
  before any click and the check asserts that (plant detected).
