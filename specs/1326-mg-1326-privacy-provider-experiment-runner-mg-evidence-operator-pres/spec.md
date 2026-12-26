# Feature Specification: Job timing that keeps queue, provider and write time apart (MG-1326)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1326-mg-1326-privacy-provider-experiment-runner-mg-evidence-operator-pres`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1326 (CAP-0040, unit codex-wave-010:51), experiment runner (mg_evidence), actor operator, capability
present, class privacy-provider-consent-spend; started under owner decisions 311 and 323. Acceptance: inject independent
queue, provider and write delays; verify the monotonic job interval contains the provider interval; a distinct source
field when provider timing is unavailable. Planted fault: copying total wall time into provider time.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: When is a provider time "copied from the job total" if the two differ by rounding? → A: When the provider span or
  provider_busy_ms is within 1 ms of job_ms while queue_ms or write_ms is above 0; that reason is reported before
  `parts_exceed_job`, which the same record would also break.
- Q: Where are the timing records kept? → A: One line per job in a `job-timing.jsonl` file of the run folder, beside the
  other run records; the check and the presentation read that file.
- Q: Is a retried job one record or several? → A: One record per attempt, carrying the attempt number; attempts are never
  merged, so a rerun's time never hides inside the first attempt's.
- Q: Time inside the job that is neither queue, provider nor write (local preparation, scoring)? → A: It is shown as
  `other_ms` = job_ms - queue_ms - provider span - write_ms (never negative, else the record is refused), labelled local
  work.
- Q: How is the presentation laid out for the operator? → A: A plain text table, one row per job attempt (job id,
  attempt, job, queue, provider span, provider busy, write, other, source, mock), unknown values shown as `-` with their
  source, and a totals row that sums only measured values and says how many rows were unknown.

### Session 2026-12-25

Answers from the engineering lead's ruling of 2026-12-25 (reversible lead decision, not an owner approval).

- Q: What does the record say when a job is cancelled while a provider call has no answer yet? → A: The record is made with
  `provider_source: open_call`: the first send and the number of sends are kept, the last answer, span and busy time are
  empty. Only a cancelled job may have exactly one send without an answer.
- Q: What happens when an answer is earlier than its own send although the job's first send and last answer are in order?
  → A: The marks are refused as `not_monotonic`, and the message names the call and both times.

## Operator boundary

Timing records of real experiment cells come from runs the operator (owner or lead) starts on consented lanes; reading
and presenting those real records is operator work. No agent starts a run that reaches a provider, and no agent reads
real run folders. This feature delivers the agent-doable part: the timing record, the check that rejects dishonest
timing, and tests with an injected clock and planted records. Mocks are labelled mocks; a mock cell's provider time is
never presented as a real model's latency.

## Background

The paid-run client already measures each provider call (`wall_ms` on every wire-log `result` line) and sums them, but
nothing records how long a whole job (one experiment cell or song) waited in the queue before it started, or how long
writing its outputs took. When an operator reads "the song took 95 s", it is unclear how much of that was the model.
The tempting shortcut, writing the job's total wall time as the provider time, makes provider latency look worse than it
is and hides queue and disk delays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The operator sees queue, provider and write time separately (Priority: P1)

For each job the timing record shows the job's own interval (from entering the queue to its last output written) and,
inside it, the queue wait, the provider interval and the write interval, all from one monotonic clock, so the operator
can see where the time went.

**Why this priority**: the acceptance's main claim; without it no timing claim about providers can be trusted.

**Independent Test**: a job run with an injected clock where the queue wait, the provider call and the write each take a
different, independent planted delay (for example 0.3 s, 1.2 s and 0.05 s); the record shows each delay in its own field,
the job interval equals their sum plus any planted gaps, and the provider interval lies inside the job interval.

**Acceptance Scenarios**:

1. **Given** planted delays queue = 0.3 s, provider = 1.2 s, write = 0.05 s, **When** the job's timing record is made,
   **Then** queue_ms = 300, provider_span_ms = 1200, provider_busy_ms = 1200, write_ms = 50, other_ms = 0,
   job_ms = 1550 (no gaps planted) and the provider interval
   starts at or after the job start and ends at or before the job end.
2. **Given** the same job with the provider delay changed and the others kept, **When** the record is made again,
   **Then** only the provider fields and job_ms change (the fields are independent).
3. **Given** a job with several provider calls, **When** the record is made, **Then** the provider interval runs from
   the first send to the last answer, `provider_calls` counts the calls, and `provider_busy_ms` (the summed call time)
   is at most the provider interval.

---

### User Story 2 - Unknown provider timing is said to be unknown (Priority: P1)

When a job's provider time cannot be measured (the backend gives no timing, or the job sent nothing), the record says
so with a source field instead of filling in a number.

**Why this priority**: a missing number presented as a measured one is the dishonesty this feature exists to stop.

**Independent Test**: a job whose backend reports no call timing; the record has `provider_source: "unavailable"`,
provider fields empty, and the job, queue and write fields still measured.

**Acceptance Scenarios**:

1. **Given** call timings measured around each send, **When** the record is made, **Then** `provider_source` is
   `measured`.
2. **Given** only per-call durations recorded by the provider's audit (no start and end marks), **When** the record is
   made, **Then** `provider_source` is `audit_duration`, `provider_busy_ms` is filled and the provider interval start and
   end are empty (a duration is not placed in time).
3. **Given** no provider timing at all, **When** the record is made, **Then** `provider_source` is `unavailable` and
   every provider field is empty, never 0 and never the job's total.
4. **Given** a job that made no provider call (offline or refused before sending), **When** the record is made, **Then**
   `provider_source` is `none_sent` and `provider_calls` is 0.
5. **Given** a job cancelled after a send and before its answer, **When** the record is made, **Then** `provider_source` is
   `open_call`, the first send and `provider_calls` (every send, the open one included) are filled, and the last answer,
   the span, `provider_busy_ms` and `write_ms` are empty.

---

### User Story 3 - A dishonest timing record is refused (Priority: P1)

The operator checks timing records before presenting them. A record whose provider time is the job's total (the planted
fault), whose provider interval sticks out of the job interval, whose marks run backwards, or whose source does not match
its fields, is refused with the reason.

**Why this priority**: the planted fault of the acceptance must be caught.

**Independent Test**: planted records, one per fault, are each refused with their own reason; an honest record passes.

**Acceptance Scenarios**:

1. **Given** a record with provider span or provider_busy_ms within 1 ms of job_ms while queue_ms or write_ms is above 0, **When** it is checked,
   **Then** it is refused as `provider_copied`.
2. **Given** a provider interval that starts before the job start or ends after the job end, **When** it is checked,
   **Then** it is refused as `provider_outside_job`.
3. **Given** marks that decrease (a later mark earlier than an earlier one), **When** it is checked, **Then** it is
   refused as `not_monotonic`; an answer earlier than its own send is refused so when the record is made, and the
   message names that call, also when other calls are in order.
4. **Given** `provider_source: unavailable` with a provider number, or `measured` without interval marks, **When** it is
   checked, **Then** it is refused as `source_mismatch`.
5. **Given** queue_ms + provider span + write_ms greater than job_ms, **When** it is checked, **Then** it is refused as
   `parts_exceed_job`.

### Edge Cases

- The queue wait may be 0 (a job that starts at once); this is a valid 0, not "unknown".
- A job cancelled before its write has `write_ms` empty and `ended: "cancelled"`; the job interval ends at the cancel mark.
- A job cancelled during a provider call has one send without an answer: `open_call`, no provider time, and it counts as
  an unknown provider row in the totals. Any other difference between sends and answers is `malformed`; an open call sent
  after the cancel mark is `provider_outside_job`.
- Wall-clock UTC times may be shown beside the record for people, but every duration and containment check uses the
  monotonic marks only, so a clock change during the job cannot produce negative or inflated times.
- Durations are whole milliseconds; a planted delay under 1 ms rounds to 0 and is still recorded as measured.
- A mock or replay provider's calls are timed the same way, and the record carries `provider_mock: true` so the time is
  never presented as a real model's latency.
- A second record for the same job and attempt is refused (`duplicate`); the first stays as written.
- A record that cannot be read as the record format (unknown mark, missing field, wrong type) is refused as
  `malformed`, never shown with numbers.
- Records written before this feature (no timing record) are presented as `timing: not_recorded`, never as zero.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each job MUST get one timing record built from monotonic marks: queue entered, job started, each provider
  send and answer, write started, outputs written (or cancelled).
- **FR-002**: The record MUST hold job_ms, queue_ms, write_ms, provider span (first send to last answer),
  provider_busy_ms (sum of call times), provider_calls, provider_source and provider_mock, each in whole milliseconds.
- **FR-003**: `provider_source` MUST be one of `measured`, `audit_duration`, `unavailable`, `none_sent`, `open_call`, and the provider
  fields MUST be filled exactly as that source allows (FR-002 and User Story 2).
- **FR-004**: The provider span MUST lie inside the job interval, starting no earlier than the job's start mark (not
  during the queue wait) and ending no later than its end mark, and queue_ms + provider span + write_ms MUST NOT exceed
  job_ms; a record that breaks either is refused. No answer may be earlier than its own send (`not_monotonic`).
- **FR-005**: The provider time MUST never be derived from the job's total; a record with provider time equal to the job
  total while any queue or write time is above 0 MUST be refused (`provider_copied`).
- **FR-006**: The experiment runner MUST offer a read-only check of timing records that reports pass or the refusal
  reason per record (`provider_copied`, `provider_outside_job`, `not_monotonic`, `source_mismatch`,
  `parts_exceed_job`, `malformed`; `duplicate` when recording) and a presentation of the parts per job for the operator.
- **FR-007**: The timing record MUST carry no prompt, answer, request id, path or credential; only marks, counts and
  durations.
- **FR-008**: A record missing for an older job MUST be shown as `not_recorded`, never as 0.
- **FR-009**: Tests MUST use an injected clock and planted records only, with zero outbound connections.
- **FR-010**: Each record MUST carry the job id and attempt number and `other_ms` (FR-004's remainder); one record per
  attempt, in the run folder's `job-timing.jsonl`.
- **FR-011**: The presentation MUST show one row per job attempt with unknown values as `-` plus their source, and a
  totals row summing measured values only, with the count of unknown rows.

### Key Entities

- **Mark**: a named point on the monotonic clock (queue_entered, started, provider_send, provider_answer,
  write_started, written, cancelled) in milliseconds from an arbitrary origin.
- **Job timing record**: the derived durations and the provider source for one job.
- **Check result**: pass, or the refusal reason, per record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With three independent injected delays, each appears exactly (to the millisecond) in its own field in 100%
  of test runs.
- **SC-002**: Changing one injected delay changes only that field and job_ms.
- **SC-003**: The planted fault (provider time copied from the job total) is refused in 100% of cases.
- **SC-004**: Each of the five dishonest-record kinds is refused with its own reason; the honest record passes.
- **SC-005**: A job without provider timing shows `unavailable` and no provider number in 100% of cases.

## Assumptions

- The monotonic clock is the platform's steady clock; it never goes backwards within one process.
- The paid-run client (tests/tools/real_validation.cpp) and other drivers write the marks; changing the paid-run client to
  write them is outside this feature (a separate id), so until then real records come from drivers that adopt the
  record format, and older runs show `not_recorded`.
- "Queue" means the wait between a job being planned and its start (lane slot or pacing), not a provider-side queue.
