# Research: MG-1351

## R1 Lane sequence input

- Decision: the paid-run client's wire logs, given in run order with repeated `--wire`.
- Rationale: the wire guard writes a `dispatch` line (provider, model, input_upper_estimate, utc) before and a `result`
  line (ok, failure_code, failure_kind, http_status, failed_before_sending, utc) after every send
  (tests/tools/real_validation.cpp:1208..1290). The client stops a run at its first failure (same file, lines 38..40 and
  1299..1304), so consecutive failures can only be seen across runs.
- Alternatives: the stage attempt ledger (tools/evidence/attempt_ledger.h): its statuses (`failed`, `rate_limit`) carry
  no failure kind or time of the send. Rejected.

## R2 Consecutive provider-side failures

- Decision: walk sent requests in order. Counts: `failure_kind` in {`overloaded`, `server_error`, `timeout`,
  `network`} with `failed_before_sending` false. Resets: an answered request (`ok` true, or `failure_code`
  `response.truncated`, which is a model outcome on an HTTP 200). Neither: `rate_limited`, every other kind, and any
  request failed before sending. Outage when the count reaches 3.
- Rationale: these four kinds are the server/transport side of `isRetryable` (src/ai/provider/provider.cpp:104..107)
  minus `rate_limited`; client errors and content refusals say nothing about the provider being down, but they do not
  prove it is up either, so they do not reset.
- Alternatives: count every failure (rejected: one bad prompt plus two 429s would be an "outage"); any failure resets
  (rejected: a 429 between two 529s would hide a real outage).

## R3 Status incidents

- Decision: own file shape `mg.evidence.status_feed/1` `{schema, provider, saved_utc, incidents:[{id, confirmed,
  start_utc, end_utc|null}]}`. Outage when a confirmed incident spans the latest counted failure's time (bounds
  inclusive; null end = open). Feed provider must equal the records' provider (else refused).
- Rationale: the tool must never fetch a page (offline rule); a fixed shape the operator fills is simple to read and to
  plant. Statuspage's own JSON has many fields and changes; adapting it is not needed for the rule.

## R4 Pacing wait

- Decision: inputs `now`, `input_tokens` and an optional snapshot (requests remaining, tokens remaining, reset). Wait =
  0 without a snapshot, when `reset <= now`, or when requests remaining > 0 and tokens remaining >= input tokens;
  otherwise `reset - now` in ms. Refused when reset is more than 24 h after now or a time is not valid UTC.
- Rationale: matches the Anthropic rate-limit headers' meaning (remaining counts with a reset time). The driver supplies
  `now`, so the command reads no clock and is deterministic.

## R5 Pacing check

- Decision: for each result line with all three snapshot fields, the next dispatch line in the same log is checked:
  if the snapshot is "not enough" for that dispatch's `input_upper_estimate`, its `utc` must be >= `ratelimit_reset_utc`;
  a shortfall fails with position and milliseconds. No result line with the fields at all → `not_recorded`.
- Rationale: it detects the planted fault (pacing skipped) from the record alone and makes no claim on records that
  cannot show it.

## R6 UTC parsing

- Decision: accept `YYYY-MM-DDTHH:MM:SS[.fff]Z` (the client's Qt ISODateWithMs output, real_validation.cpp:349) and
  `+00:00`; convert with `std::chrono::sys_days`; anything else is refused. No regular expressions.
