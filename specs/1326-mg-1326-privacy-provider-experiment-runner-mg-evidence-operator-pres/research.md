# Research: job timing (MG-1326)

## R1. Clock

- Decision: durations from `std::chrono::steady_clock` milliseconds behind an injectable `std::function<std::int64_t()>`;
  UTC is never used for a duration.
- Rationale: steady_clock never goes backwards; injection makes the acceptance's "independent delays" exact without
  sleeping (tests take milliseconds, not seconds).
- Alternatives: real sleeps in tests (slow and flaky under load); system_clock (jumps).

## R2. Existing provider timing

- Decision: two existing shapes map to sources: per-call send/answer marks → `measured`; a per-call duration only
  (audit `latency_ms`, include/midigenesis/ai/audit.h; wire-log `result.wall_ms`, tests/tools/real_validation.cpp:1281)
  → `audit_duration` (busy filled, span empty).
- Rationale: a duration without placement cannot prove containment; the record must say which it has.

## R3. Detecting the planted fault

- Decision: `provider_copied` when provider span or busy is within 1 ms of job_ms while queue_ms > 0 or write_ms > 0;
  checked right after `malformed`. Fixed order: `malformed`, `provider_copied`, `not_monotonic`, `provider_outside_job`,
  `parts_exceed_job`, `source_mismatch`; the first failing reason is reported.
- Rationale: one stable reason per record makes tests and operator reports deterministic.

## R4. Marks file

- Decision: JSONL lines `{"mark": NAME, "t_ms": INT}` for queue_entered, started, provider_send, provider_answer,
  write_started, written, cancelled; `{"mark": "provider_call", "duration_ms": INT}` for audit durations; plus one header line
  `{"job": ID, "attempt": N, "provider_mock": BOOL, "provider_called": BOOL}`. Unknown mark names are `malformed`.
- Rationale: a Python step script or the C++ client can write it with no shared library; the C++ side owns all logic
  (CLAUDE.md: heavy experiment logic in C++).

## R5. Presentation

- Decision: `job-timing show` prints a fixed-width table (job, attempt, job, queue, provider span, busy, write, other,
  source, mock) and a totals row of measured values with an unknown-row count; a refused line is shown as
  `refused: <reason>` with no numbers.
- Rationale: a refused record must not be presented as numbers.
