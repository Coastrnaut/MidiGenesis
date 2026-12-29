# Contract: parallel batch report and budgets (MG-4723)

- Every job with outcome `conflict` carries its stored candidate id, whatever the batch's candidate option.
- The budget block gains `"overreported_tokens": <int>` (0 when no reply overreports): reported output above the
  request's limit. The `tokens` figure stays the full reported usage (uncapped); the overreport is already inside it.
- No new send, resend or provider switch: a refused reservation sends nothing.
- A request with no output limit reserves the worst-case output (model maximum, else 128000) in the batch budget and in
  the workspace budget reservation; when that is over the limit, the request is refused before sending
  (`orch.parallel.budget_tokens` / the workspace budget codes, unchanged texts).
