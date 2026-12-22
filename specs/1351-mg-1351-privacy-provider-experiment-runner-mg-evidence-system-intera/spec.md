# Feature Specification: Provider outage decision and pre-dispatch pacing check (MG-1351)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1351-mg-1351-privacy-provider-experiment-runner-mg-evidence-system-intera`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1351 (CAP-0065; units R-IDEA-42524:res1, R-IDEA-42614:res1, R-IDEA-42708:res1, NA-0122), experiment
runner (mg_evidence), actor system, capability interact, class privacy-provider-consent-spend, started under owner
decisions 311 and 323. AC-1 "decide provider outage": an outage is set by a status incident or by 3 consecutive
failures; test `backlog.cap_0065.ac01_decide_provider_outage_script` [fail: outage declared after one failure]. AC-2
"pre-dispatch pacing": the driver waits on the rate-limit headers before each request; test
`backlog.cap_0065.ac02_pre_dispatch_pacing_driver_waits_on_` [fail: a planted record where the pacing step is
skipped]. The ledger notes "corrected AC text pending" from the review's split verdict; this spec uses the AC text as it
stands and records that note.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which run records make up a lane's sequence? → A: The paid-run client's wire logs, named one per run in run order;
  each result line gives the time, whether it was answered, the failure kind and whether it failed before sending, and
  each dispatch line names the provider. The paid client stops a run at its first failure, so a streak of three spans
  several runs.
- Q: Which failures must a confirmed incident cover? → A: The latest provider-side failure of the sequence (the one
  that prompted the question); an incident that covers only older failures is reported as a note, not an outage.
- Q: What exit codes do the commands use? → A: The outage decision and the pacing decision exit 0 whatever they answer
  (the answer is in the report); the pacing check exits 0 on pass or not recorded and 5 on a skipped wait; 7 refused, 3
  unreadable, 2 usage.
- Q: When is a snapshot "not enough" for the next request? → A: When remaining requests are 0, or remaining tokens are
  below the next request's worst-case input estimate (the dispatch line's `input_upper_estimate`).
- Q: What does the saved status feed look like? → A: A small JSON file of the evidence tool's own shape (schema
  `mg.evidence.status_feed/1`): provider, the time it was saved, and incidents with id, confirmed (true or false), start
  time and end time (or none while open). The operator fills it from the provider's status page.

## Background

A paid lane runs cells one after another. When requests fail, the lane must tell two very different situations apart:
the provider is down (pause the lane, do not burn cells, do not switch keys or resend), or one request failed for its
own reason (that cell is recorded as failed and the lane goes on). Deciding "outage" after a single failure throws away
good lane time; never deciding it lets a lane fail cell after cell. Today the decision is made by a person reading logs.

Separately, the provider tells each caller how much of its rate limit is left and when it refills. A driver that sends
the next request while the limit is exhausted gets a rate-limit refusal it could have avoided. The rule is: before each
request, if the last answer said nothing (requests or tokens) is left, wait until the stated refill time.

**Who runs what**: paid lanes are owner- or operator-run only, under their consented standing GOs; no agent runs one.
The provider status feed is saved to a file by the operator (this tool never fetches anything). This feature delivers
two read-only decisions and a record check in the evidence tool, tested on planted files. Recording the rate-limit
values in the paid-run client's records is a proposed split (a new id, see Assumptions): until it lands, the pacing
check reports "not recorded" for records without those values and makes no claim.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Decide whether the provider is down (Priority: P1)

The lane driver, after a failed cell, asks the evidence tool whether this is an outage. It gives the lane's run records
in the order they ran and, when the operator saved one, the provider's status feed. The tool answers "outage" when a
confirmed incident in the feed covers the time of the failures, or when the last three requests that reached the
provider all failed for provider-side reasons (overloaded, server error, timeout, network). Otherwise it answers "no
outage", with the count of consecutive provider-side failures so far.

**Why this priority**: AC-1.

**Independent Test**: planted run records and feeds; the answer for each case below.

**Acceptance Scenarios**:

1. **Given** one overloaded failure after answered requests and no feed, **When** the decision runs, **Then** it answers
   no outage (consecutive 1) — the planted fault "outage declared after one failure" must not happen.
2. **Given** three consecutive provider-side failures spread over three cells, **When** the decision runs, **Then** it
   answers outage, reason `consecutive_failures`, naming the three failure times.
3. **Given** two provider-side failures, then an answered request, then one failure, **When** the decision runs, **Then**
   it answers no outage (consecutive 1).
4. **Given** one failure inside the time span of a confirmed incident in the saved feed, **When** the decision runs,
   **Then** it answers outage, reason `status_incident`, naming the incident id.
5. **Given** an incident in the feed that is not confirmed (investigating only) and one failure, **When** the decision
   runs, **Then** it answers no outage and reports the unconfirmed incident as a note.
6. **Given** three consecutive rate-limit refusals (HTTP 429), **When** the decision runs, **Then** it answers no outage:
   a rate limit is paced, never an outage (and never a key switch).

---

### User Story 2 - Know how long to wait before the next request (Priority: P1)

Before each request the driver asks how long to wait, giving the last answer's remaining requests, remaining tokens,
refill time, the current time and the request's worst-case input tokens. The answer is 0 when enough is left, else the
milliseconds until the refill time.

**Why this priority**: AC-2's rule, as a decision a driver can call.

**Independent Test**: planted values in, wait out.

**Acceptance Scenarios**:

1. **Given** 5 requests and 10,000 tokens left and a request needing 2,000 tokens, **When** asked, **Then** the wait is 0.
2. **Given** 0 requests left and a refill 1.5 s after now, **When** asked, **Then** the wait is 1,500 ms.
3. **Given** 1,000 tokens left and a request needing 2,000, refill 3 s after now, **When** asked, **Then** the wait is
   3,000 ms.
4. **Given** a refill time already past, **When** asked, **Then** the wait is 0.
5. **Given** no values at all (the first request of a run), **When** asked, **Then** the wait is 0 and the answer says
   "no snapshot".

---

### User Story 3 - Prove from the record that the driver waited (Priority: P1)

After a run, a researcher checks the run's record: for every request sent after an answer that said the limit was
exhausted, the request was dispatched no earlier than the stated refill time.

**Why this priority**: AC-2's test; it catches a driver that skipped the pacing step.

**Independent Test**: a planted record that paces correctly passes; a planted record with one early dispatch fails.

**Acceptance Scenarios**:

1. **Given** a record where each dispatch after an exhausted answer is at or after its refill time, **When** checked,
   **Then** it passes and reports how many requests needed a wait.
2. **Given** a record where one dispatch is 200 ms before the refill time of the answer before it, **When** checked,
   **Then** it fails (`evidence.pacing.skipped`), naming that request's position and the shortfall in milliseconds.
3. **Given** a record whose answers carry no rate-limit values (records made before the split lands), **When** checked,
   **Then** it reports `not_recorded` (exit 0 with no claim), never a pass.

### Edge Cases

- Requests refused before sending (cap, pause, consent) did not reach the provider: they neither count toward nor reset
  the consecutive count. Rate-limit refusals and client-side errors (invalid request, authentication, permission, not
  found, spend limit, content refusal) also neither count nor reset; only an answered request resets it.
- A failure exactly on an incident's start or end time counts as inside it; an incident with no end time is open and
  covers every later failure.
- A feed for another provider (its provider name differs from the records') is refused, not ignored.
- An empty sequence of records: no outage, consecutive 0.
- Records from two providers in one sequence: refused (one decision is for one provider).
- A clock value that is not a valid UTC time, or a refill time more than 24 hours after now: refused (no wait longer
  than a day is ever advised).
- The pacing check looks at one run's record at a time: the first request of a run is compared only with answers of
  that run (a new run starts with no snapshot, as the driver does). Checking across the runs of a lane would need the
  lane's own pacing line, part of the proposed split.
- Mock records never count as a real provider's evidence. A wire log does not say whether its run was a mock run, so
  the operator declares it with an option; every answer carries the label as declared (`mock`, `real` or `unknown`
  when not given), never as read.
- The decision never pauses, switches, resends or contacts anything itself; it only answers. What the driver does with
  "outage" (pause the lane and announce it) is the driver's existing rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The evidence tool MUST offer a read-only outage decision over a lane's run records (in run order) and an
  optional saved status feed, answering outage or no outage with the reason (`status_incident` or
  `consecutive_failures`), the consecutive provider-side failure count and the failures or incident it rests on.
- **FR-002**: Provider-side failures are requests that were sent and failed as overloaded, server error, timeout or
  network. Outage by failures MUST need at least 3 consecutive provider-side failures; 1 or 2 MUST never give outage.
- **FR-003**: Outage by status MUST need a confirmed incident of the same provider whose time span covers the latest
  provider-side failure of the sequence; an unconfirmed incident, or one covering only older failures, is only reported
  as a note.
- **FR-004**: Rate-limit refusals MUST never count toward an outage.
- **FR-005**: The evidence tool MUST offer a read-only pacing decision: given remaining requests, remaining tokens,
  refill time, the current time and the request's worst-case input tokens, it returns the wait in milliseconds (0 when
  enough is left, when no snapshot is given, or when the refill time is past).
- **FR-006**: The evidence tool MUST offer a read-only pacing check of a run record that fails when any request was
  dispatched before the refill time stated by the answer before it, when that answer said the requests or tokens left
  were not enough, and reports `not_recorded` (no claim) when the record holds no rate-limit values.
- **FR-007**: All three commands MUST read only the files named, write nothing but their report, start no program,
  read no credential or environment variable and open no connection; the status feed is a file saved by the operator.
- **FR-008**: Reports MUST hold times, counts, positions, codes and incident ids only: no prompt, response, request id,
  key label, account or absolute path.
- **FR-009**: Records and feeds that lack a field these commands need MUST take the old route: refused with a code
  naming what is missing, or `not_recorded` for the pacing check; nothing is guessed.
- **FR-010**: Tests MUST use planted records and feeds only, with zero outbound connections; mock records never count
  as a real model's evidence.

### Key Entities

- **Lane sequence**: the run records of one lane in run order; per sent request its time, outcome and failure kind.
- **Status feed**: a saved file of incidents of one provider: id, confirmed or not, start time, end time or open.
- **Outage verdict**: outage or not, reason, consecutive count, the supporting failure times or incident id, mock label.
- **Rate-limit snapshot**: remaining requests, remaining tokens, refill time, from one answer.
- **Pacing verdict**: pass, fail with position and shortfall, or not recorded; count of requests that needed a wait.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On 6 planted outage cases (one failure, three failures, interrupted streak, confirmed incident,
  unconfirmed incident, three rate limits) the decision gives the expected answer 6 of 6; one failure never gives outage.
- **SC-002**: On 5 planted pacing inputs the advised wait is exact to the millisecond, 5 of 5.
- **SC-003**: A planted record with one early dispatch fails and names it; a correctly paced record passes; a record
  without rate-limit values reports not recorded: 3 of 3.
- **SC-004**: Tests make 0 outbound connections and start 0 provider processes.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, SC-001; fail case "outage declared after one failure" → scenario 1.1.
- AC-2 → User Stories 2 and 3, FR-005, FR-006, SC-002, SC-003; fail case "pacing step skipped" → scenario 3.2.
- Offline, privacy, old route → FR-007..FR-010, SC-004.

## Assumptions

- Proposed split (new id needed): the paid-run client and the provider adapter record the provider's rate-limit values
  on each answer as `ratelimit_requests_remaining`, `ratelimit_tokens_remaining` and `ratelimit_reset_utc` and the driver calls the pacing decision before
  each dispatch. That changes the paid client and the provider layer, so it is not planned here; this feature defines
  the values' names so the split can write them.
- The status feed format is the evidence tool's own small file shape, filled by the operator from the provider's status
  page; the tool never reads the page itself.
- Sibling MG-1323 (operator view of the status feed and failures) uses the same decision; this feature owns the rule.
- The ledger's "corrected AC text pending" note may change the wording of AC-1/AC-2 later; a change of meaning would be
  a new id (cycle-time rule 8), a wording change a wording note.
