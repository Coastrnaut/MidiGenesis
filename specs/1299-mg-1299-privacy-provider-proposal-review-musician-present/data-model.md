# Data model: MG-1299

Optional members on existing MG-505 records (workspace event log); absent members read as before.

| Record | New member | Type and rule |
|---|---|---|
| `revision.result` (`mg.revision.result/1`) | `reason` | string, <= 500 bytes, redacted product failure message; only on outcome failed |
| `revision.result` | `stop` | object `{stop_reason: string (stopReasonName), output_tokens: int >= 0, reasoning_tokens: int >= 0 or absent}`; only when the failure came from a provider response |
| `revision.dispatch` (`mg.revision.dispatch/1`) | `retryOf` | string, event id of the failed `revision.result` it retries; only on retries |

View (`RevisionRequestView`, in memory): `reason`, `stopReason`, `outputTokens` (optional), `reasoningTokens`
(optional), `retries` (count of dispatches with `retryOf`), `retryAvailable()` = state failed && route provider &&
retries < 3.

State transitions (unchanged fold): saved → uncertain (dispatch) → failed (result) → uncertain (retry dispatch) →
stored | refused | failed. Retry from failed only.
