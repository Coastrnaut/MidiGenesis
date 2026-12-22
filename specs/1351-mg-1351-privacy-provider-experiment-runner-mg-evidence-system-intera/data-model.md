# Data model: MG-1351

## Wire log lines read (format owned by the paid-run client)

| Line | Fields used |
|------|-------------|
| `dispatch` | `provider`, `input_upper_estimate`, `utc`, `model` (mock label from `provider` `mock` is not used; see below) |
| `result` | `ok`, `failure_code`, `failure_kind`, `failed_before_sending`, `utc`; snapshot fields (split): `ratelimit_requests_remaining` (int >= 0), `ratelimit_tokens_remaining` (int >= 0), `ratelimit_reset_utc` (UTC) |
| other events | ignored |

The mock label: a wire log of a `--mock yes` run is named mock by its run record; the commands take `--mock yes|no`
(default `no` = unknown) only to label the report, and say "label declared" (they cannot read it from the wire log).

## Status feed `mg.evidence.status_feed/1`

```json
{"schema":"mg.evidence.status_feed/1","provider":"claude","saved_utc":"2026-12-22T10:00:00Z",
 "incidents":[{"id":"inc-1","confirmed":true,"start_utc":"2026-12-22T09:00:00Z","end_utc":null}]}
```

Rules: `id` non-empty and unique; `confirmed` boolean; `start_utc` valid UTC; `end_utc` valid UTC >= start or null.

## Outage verdict `mg.evidence.provider_outage/1`

`outage` (bool), `reason` (`status_incident` | `consecutive_failures` | none), `consecutive` (int), `failures`
(UTC list of the counted streak), `incident` (id), `notes` (unconfirmed or older incidents by id), `provider`, `mock`.

## Pacing `mg.evidence.pacing/1`

- wait: `wait_ms` (int), `basis` (`no_snapshot` | `enough` | `reset_past` | `requests_exhausted` | `tokens_short`).
- check: `verdict` (`pass` | `fail` | `not_recorded`), `waits_needed` (int), `position` (1-based dispatch), `short_ms`.

## State

Stateless; nothing written.
