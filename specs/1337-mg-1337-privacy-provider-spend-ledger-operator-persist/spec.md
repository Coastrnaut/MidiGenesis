# Feature Specification: Per-request cost records of a paid run (MG-1337)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1337-mg-1337-privacy-provider-spend-ledger-operator-persist`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1337 (ledger source CAP-0051; units R-IDEA-30731, R-IDEA-43418:res2, R-IDEA-10947, R-IDEA-10911,
R-IDEA-10949, NA-0338, NA-0577, NA-0754; actor operator; artifact spend ledger; persist), started under owner decisions
311 and 323. The ledger acceptance has eight items without AC numbers or test names; they are numbered here in ledger
order. AC-1: three tasks with different call counts, one with a refusal; usage reported per attempted task with the
origin of each token count; planted failure: failed tasks left out. AC-2: synthetic multi-key reported totals
reconciled with call receipts, rollover and unresolved costs included; planted failure: an undercount on the second key.
AC-3: integer micro-USD round trip at price boundaries with zero and unknown cache-write tokens, compared with an
independent fixed-point computation; planted failure: float rounding, or a missing count read as zero. AC-4: one cache
write and one cache read at the same base price give separate billed, booked and uncached-equivalent values and a
separate write-token count; planted failure: the read count substituted for the write count. AC-5: the key ring and the
validation budget, given identical roles, limits, a truncated response and known and unknown usage, both agree with an
independent formula and billing; planted failure: both callers sharing the same wrong estimator. AC-6: a fresh and a
cached request on the same uncached reference tariff give the same uncached-equivalent cost; planted failure: the
reference changing with the discount. AC-7: with token usage held fixed and the number of attempted tasks changed, the
per-task metric changes with its denominator. AC-8: missing, endpoint-reported and locally estimated fields are
replayed; only endpoint-reported values carry the reported label; planted failure: a local estimate labelled reported.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Where are the records written, and what happens when no place is given? → A: The paid-run driver takes
  `--spend-records FILE` (a file in the run's output folder, never in a repository); without it no record is written and
  the run behaves as before.
- Q: What exactly is "booked" in a record? → A: The amount the shared charge rule books for the attempt: the priced
  reported usage when usage is reported and priced, else the reserved worst case; 0 for a request refused before sending and for a released request (a credit or
  provider refusal, by the MG-871 amendment 001 table).
- Q: How are amounts rounded? → A: Each usage class is rounded up to the next micro-USD once (the MG-1153 and MG-1336
  rule); sums are exact integer additions with overflow refused.
- Q: How is a per-task figure written when the total does not divide evenly? → A: As the integer total, the denominator
  (attempted tasks) and the quotient rounded half up; the denominator is always printed beside the figure.
- Q: What are the key-ring "receipts" compared with? → A: The key-ring ledger's spent and reserved amounts per key and its
  rollover records; spent must equal the sum of booked amounts of settled records on that key, reserved the sum of the
  worst cases of its unresolved records, with no tolerance.

## Who does what

- **Operator-run, never done by an agent**: paid runs on real keys; comparing the records with the provider's own usage
  page. Neither is planned or tested here.
- **Agent-doable (this feature)**: the cost record, its file, the shared worst-case and charge rule, the per-task and
  per-key summaries, and checks on mock providers and planted records only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every paid request leaves one exact cost record (Priority: P1)

During a paid run the operator's driver writes one cost record per request to the run's records: which task and role
made it, which key carried it, the outcome, every token count by class (input, cache read, cache write 5-minute and
1-hour, output, reasoning) with its origin (reported by the endpoint, estimated locally, or missing), and the amounts in
whole micro-USD: billed (from reported usage), booked (what the spend ledger charged), uncached-equivalent and the
reserved worst case. A count that is missing stays missing; it is never written as zero.

**Why this priority**: AC-3, AC-4, AC-8; records that round in floating point, merge cache writes with reads or call a
local estimate "reported" cannot be reconciled with a bill.

**Independent Test**: build records from mock answers with planted usage at price boundaries; write, read back and
compare every field with an independent fixed-point answer key.

**Acceptance Scenarios**:

1. **Given** usage whose priced amount lies exactly on and just past a micro-USD boundary, **When** the record is
   written and read back, **Then** every amount is the same whole number of micro-USD the independent computation gives.
2. **Given** a request that reported 0 cache-write tokens and one that reported none, **When** recorded, **Then** the
   first has write tokens 0 labelled reported and the second has write tokens absent labelled missing, and the second's
   billed amount is absent rather than computed with 0.
3. **Given** one cache write and one cache read at the same base price, **When** recorded, **Then** billed, booked and
   uncached-equivalent are separate values and the write-token count is the write count, not the read count.
4. **Given** a replayed record set with missing, endpoint-reported and locally estimated fields, **When** read,
   **Then** only endpoint-reported values carry the label `reported`.

---

### User Story 2 - Usage per attempted task (Priority: P1)

After a run the operator reads usage per task: for each task that was attempted (one with a refusal included) its calls,
tokens and amounts, and run figures divided by the number of attempted tasks.

**Why this priority**: AC-1, AC-7; usage given per token or only as a run total hides what a task costs, and leaving out
failed tasks flatters the figure.

**Independent Test**: three planted tasks with 1, 2 and 4 calls, one refused; the summary lists all three; changing the
number of attempted tasks with usage fixed changes the per-task figure.

**Acceptance Scenarios**:

1. **Given** three attempted tasks with 1, 2 and 4 calls where one call was refused, **When** summarised, **Then** all
   three tasks appear with their call counts and the refused call is counted in its task.
2. **Given** the same token usage spread over 3 or over 4 attempted tasks, **When** summarised, **Then** the per-task
   metric is the total divided by 3 and by 4 respectively.
3. **Given** the planted summariser that drops failed tasks, **When** compared with the answer key, **Then** the check
   fails and names the missing task.

---

### User Story 3 - Key totals agree with call receipts (Priority: P2)

A run spends on two keys with an announced rollover between them. The operator compares each key's spent and reserved
amounts in the key ring with the sum of the cost records that name that key, including unresolved requests still held at
their worst case.

**Why this priority**: AC-2; a key-ring total that under-counts the second key after a rollover leaves money unexplained.

**Independent Test**: planted two-key ring, a rollover record and records with known, unknown and unresolved costs; the
per-key comparison matches the answer key.

**Acceptance Scenarios**:

1. **Given** records on key 1, a rollover, and records on key 2 including one unresolved request, **When** reconciled,
   **Then** for each key spent equals the sum of its charged records and reserved equals the sum of its unresolved worst
   cases.
2. **Given** the planted undercount on the second key, **When** reconciled, **Then** the mismatch names key 2 and the
   amount.

---

### User Story 4 - One worst case and one charge rule for both paths (Priority: P2)

The same request passing through the key ring and through the validation budget is reserved at the same worst case and,
after the answer, charged by the same rule: reported usage when reported, the worst case when not, and a truncated answer
(stopped at its output limit) is an answered request, never treated as unbilled.

**Why this priority**: AC-5, AC-6; two estimators gave two different worst cases for one request, and the ring booked
truncated answers as unbilled.

**Independent Test**: identical roles, limits, a truncated mock answer, known and unknown usage through both paths;
both bookings equal an independent formula; a planted shared wrong estimator is caught by that formula.

**Acceptance Scenarios**:

1. **Given** a truncated mock answer with reported usage, **When** settled on both paths, **Then** both charge the
   reported usage priced by the independent formula.
2. **Given** a truncated mock answer without usage, **When** settled on both paths, **Then** both charge the worst case
   and neither releases it.
3. **Given** a fresh and a cached request on the same tariff, **When** recorded, **Then** both have the same
   uncached-equivalent cost, whatever discount the cached one received.
4. **Given** both paths wired to the same planted wrong estimator, **When** compared with the independent formula,
   **Then** the check fails on both.

### Edge Cases

- A request rejected as invalid before the budget's checks (for example a malformed request): not a paid request, no
  record.
- A request refused before sending: one record with outcome `refused_unsent`, every amount 0 and every count absent.
- A request cancelled or timed out after sending: outcome `uncertain`, booked at its worst case, billed absent.
- A price missing for a class the usage reports: billed absent (`unpriced`), never 0; the worst case was already refused
  before sending by the existing unpriced rule.
- A negative reported token count: the record is refused (`negative count`) and the request is marked uncertain;
  nothing is resent.
- A cost overflow of 64-bit micro-USD: the record is refused and the request is marked uncertain; nothing is resent.
- A record file that cannot be written: the driver stops before the next send (no send without its record), as the key
  ring does on a failed save.
- Reasoning tokens: recorded only when the endpoint gave a reasoning breakdown; otherwise absent, never 0.
- Cache-write split: the 1-hour share is the endpoint's own breakdown of the cache-write count (labelled `reported`,
  0 included, as the MG-1134 usage rows read it); the 5-minute share is the cache-write count minus the 1-hour share.
  The split is never estimated locally.
- A mock provider: every record carries `mock: true` and 0 billed micro-USD; mock records never count as a real model's.
- Records written before this feature do not exist; ledgers and audits of earlier runs are read as before.

### Changed bookings (lead ruling 2026-12-22)

Lead ruling of 2026-12-22: the stricter shared charge rule is right (when the cost is uncertain, the worst case is
booked). The bookings that change, old beside new:

| Case (no usage reported) | Key ring before (MG-871 amendment 001 table) | Validation budget before | Both after (shared rule) |
|---|---|---|---|
| Answer cut at its output limit (`response.truncated`) | held: worst case reserved until resolved | as budget.cpp books it today (read at budget.cpp:480-500 and written into this cell before the code changes; part 2's first task) | charged at the worst case, final |
| Server error or overload after sending (HTTP >= 400, not a credit or provider refusal) | held at the worst case | 0 (budget.cpp:495-496: assumed not billed) | held at the worst case until resolved |
| Credit refusal or provider refusal | released (0) | 0 | released (0), unchanged |
| Refused before sending | 0 | 0 | 0, unchanged |

Records, ledgers and cost tables already written are never recalculated: the new rule applies to requests settled after
the change, and the MG-871 cost table is updated openly by its amendment with these rows (the old values kept beside the
new ones). The change is part 2 of this id (AC-5, plan.md Splits).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each request of a paid run that reaches the budget's checks (sent, or refused by a cap, pace, cancel or
  preflight check) MUST produce exactly one cost record (`mg.spend_record/1`)
  naming request, task, role, key label, lane, attempt, outcome and mock flag.
- **FR-002**: Every token count MUST be stored per class (input, cache read, cache write 5-minute, cache write 1-hour,
  output, reasoning) with an origin label `reported`, `estimated` or `missing`; a missing count MUST be absent, never 0.
- **FR-003**: Only values taken from the endpoint's usage report MAY carry `reported`; values from the local estimate
  MUST carry `estimated`.
- **FR-004**: Every amount MUST be a whole number of micro-USD computed with fixed-point arithmetic from a dated tariff
  (each class rounded up once); floating-point values MUST NOT enter a record.
- **FR-005**: A record MUST hold billed (absent unless every reported class is priced), booked, uncached-equivalent
  (every input-side token at the plain input rate, output at the output rate) and reserved worst case separately.
- **FR-006**: The uncached-equivalent of a request MUST NOT depend on cache hits, cache writes or discounts.
- **FR-007**: The key ring and the validation budget MUST reserve a request at one shared worst case and settle it by
  one shared charge rule; a truncated answer MUST be charged as answered (reported usage, else the worst case).
- **FR-008**: A per-task summary MUST list every attempted task (refused and failed calls included) with calls, tokens
  by class and amounts, and MUST give run figures divided by the number of attempted tasks, naming that denominator.
- **FR-009**: A per-key reconciliation MUST compare each key's spent and reserved amounts in the key ring with the sums
  of the records naming that key (charged and unresolved), across rollovers, and name every key that differs; the comparison starts from each key's spent and reserved amounts
  written at the start of the run, so earlier runs' spend is not a difference.
- **FR-010**: Records MUST be appended one per line and flushed before the next request is sent; a failed write MUST
  stop further sends of that run; a record path outside the run's folder, an existing file or a file that cannot be opened MUST be refused before
  the first send.
- **FR-011**: Records MUST hold labels, counts, codes and amounts only: no prompt, answer, key, credential, account
  e-mail or path.
- **FR-012**: Reservation before send, no automatic resend and no silent provider or key switch stay unchanged; writing
  a record never sends, retries or switches anything.
- **FR-014**: The driver MUST write records only when `--spend-records FILE` is given; per-task figures MUST be written
  as total, denominator and quotient rounded half up, in a summary file written beside the records when the run ends or
  stops; the per-key comparison MUST use the key-ring ledger's spent,
  reserved and rollover records with no tolerance.
- **FR-015**: Each record MUST carry exactly one outcome: `charged_reported` (usage reported and every class priced;
  booked = billed), `unpriced` (usage reported, a class without a price; booked = worst case, billed absent),
  `charged_worst` (answered without usage, truncated answers included; booked = worst case), `held_unresolved`
  (uncertain after sending: timeout, cancel, network loss after sending or a malformed answer; booked = worst case),
  `released` (credit or provider refusal with HTTP 400 or above, or failed before sending; booked 0) or `refused_unsent`
  (refused by a local check before sending; booked 0). The selection is the MG-871 amendment 001 table, with one
  change: a truncated answer (failure code `response.truncated`, an answer cut at its output limit) is `charged_worst`
  (or `charged_reported` with usage), never held or released; other `response.*` failures stay `held_unresolved`.
- **FR-016**: The driver's decimal prices MUST be turned into the fixed-point tariff exactly (at most six fraction
  digits per USD-per-million-tokens price); a price that cannot be turned exactly makes the request unreservable and
  nothing is sent, as an unknown price is today.
- **FR-017**: Where the shared charge rule books more than the validation budget booked before (some failures after
  sending with HTTP 400 or above and no usage were booked as 0), the new booking is the stricter one; no booking becomes
  lower, and no reservation, resend or switch changes.
- **FR-013**: Runs without a record sink configured MUST write no record and otherwise behave as before (the old
  route), except for the shared worst case and charge rule of FR-007 and FR-017, which apply to every paid run; the
  key-ring ledger and the budget ledger formats are not changed.

### Key Entities

- **Cost record**: one per request; identity, outcome, counts with origin labels, amounts in micro-USD, tariff date.
- **Tariff**: dated per-class rates in micro-USD per million tokens, in MG-1336's `mg.spend_tariff/1` form and fixed-point
  pricing, built from the driver's own prices (no second price source).
- **Task summary**: per attempted task, counts and amounts; run figures per attempted task.
- **Key reconciliation**: per key, ring amounts against record sums, with differences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted record, 100% of stored amounts equal the independent fixed-point answer key.
- **SC-002**: Each of the eight planted failures (dropped failed task, second-key undercount, float rounding or zero
  for missing, read count as write count, shared wrong estimator, discount-dependent reference, fixed denominator,
  estimate labelled reported) is caught (8 of 8).
- **SC-003**: A record set written and read back is identical field for field.
- **SC-004**: The checks contact no provider and cost 0 USD.

## Traceability

- AC-1 → US2, FR-008. AC-2 → US3, FR-009. AC-3 → US1, FR-002, FR-004, FR-016. AC-4 → US1, FR-005. AC-5 → US4, FR-007, FR-015, FR-017.
  AC-6 → US4, FR-006. AC-7 → US2, FR-008. AC-8 → US1, FR-002, FR-003. Safety and old route → FR-010..FR-014.

## Assumptions

- "Task" is the task label the driver passes for each request (the role task of the run), not a new identifier.
- "Ring" is the MG-871 key ring and "validation" is the budget of the paid-run driver (the validation tool); both sit in
  the provider chain of the driver.
- The tariff form and its fixed-point pricing are MG-1336's (`mg.spend_tariff/1`), so reconciliation and records price
  alike; the records' tariff is built from the driver's prices.
- The studio window has no part in this feature.
