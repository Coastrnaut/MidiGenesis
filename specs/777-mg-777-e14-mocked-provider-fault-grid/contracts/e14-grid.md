# Contract: E14 expected-state table (frozen before any run)

Every row: label `mock`, 0 USD. State `failed:<kind>` ends with exit 10 (MG-685: a provider failure exits 10 and
reports the terminal state); `ok` ends with exit 0. Calls = provider calls the mock records for the request.

| Fault (schedule entry on call 1) | none | rate_limit_only | resilient |
|---|---|---|---|
| timeout (latency_ms 0) | failed:timeout, 1 | failed:timeout, 1 | failed:timeout, 1 |
| rate_limited (http_status 429, retry_after_ms 0) | failed:rate_limited, 1 | ok, 2 | ok, 2 |
| server_error (http_status 503) | failed:server_error, 1 | failed:server_error, 1 | failed:server_error, 1 |
| malformed_output (text `{"tempo": `) | failed:malformed_output, 1 | failed:malformed_output, 1 | failed:malformed_output, 1 |
| refusal | failed:refusal, 1 | failed:refusal, 1 | failed:refusal, 1 |
| truncated_stream | failed:truncated_stream, 1 | failed:truncated_stream, 1 | failed:truncated_stream, 1 |
| uncertain_delivery | failed:uncertain_delivery, 1 | failed:uncertain_delivery, 1 | failed:uncertain_delivery, 1 |

- The two `ok, 2` cells are the only allowed resends (a rate limit is the only auto-resendable kind); a second call in
  any other cell is a state violation, and in an uncertain_delivery cell also an automatic resend.
- Result keys written by `scripts/experiments/e14/analysis.py`: see [data-model.md](../data-model.md) (Result).
