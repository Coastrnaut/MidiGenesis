# Feature Specification: Concurrent budget guards beyond one reservation (MG-2529)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2529-mg-2529-extends-mg-485-provider-budget-ledger`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2529 (R8-256; units R-IDEA-41654, R-IDEA-7537:res1), a rule-8 addition to the passed MG-485 provider
budget ledger, started under owner decisions 311 and 323. AC-1: concurrency guards cover reservations; retained
context, the call breaker and the cost policy are additional. AC-2: a concurrent single-call reservation is distinct from
multi-call eligibility and liveness. AC-3: a view that separates uncertain attempts from retained musical results after
a concurrent limit (CX013-0235).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does the call breaker count failures per role or for the whole session? → A: For the whole session budget
  (conservative: one failing provider stops every role of that session); per-role breakers are out of scope.
- Q: After a person resets the breaker, do earlier failures still count? → A: No; the consecutive count restarts from the
  first sent attempt settled after the reset event.
- Q: Who may set the cost policy and breaker threshold? → A: Only a person, when opening the session or through an
  explicit set command; agents and roles cannot change them (refused with `ws.budget.not_permitted`).
- Q: What is the bound on waiting for admission (liveness)? → A: The store's write wait of at most 5 seconds; when it is
  exceeded the reservation is refused with `ws.store.busy` and nothing is sent or queued.
- Q: How do people read the eligibility check and the uncertainty view outside the studio window? → A: Through the
  existing read-only studio CLI budget commands: `budget check` gains a planned-call count, and a new read-only
  `budget uncertainty` command prints the grouped view; the studio window display is a GUI split.
- Q: How does a person give the retained context (added 2026-12-31, ruling 581)? → A: `--retained-tokens N` of `budget check` and
  `provider send`, 0 to 1,000,000,000,000, default 0. It's the size of the conversation that the provider keeps, as the person knows it.

## Background

MG-485 made one guarantee: concurrent callers cannot together reserve more than a session or role limit allows, because
admission runs inside one store write transaction (`core.provider_budget_concurrency`). Three other rules that also
decide whether a call may go out were left outside that transaction and untested under concurrency: the retained
context a call carries (input tokens already held in the conversation), a call breaker that stops a run after repeated
failed or uncertain calls, and the per-call cost policy. MG-485 also only answers "may this one call go out now"; it
cannot answer "can this whole multi-call plan still finish" without reserving, and it does not show the musician, after
a limit stops parallel work, which calls are uncertain and which produced music that was kept.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every admission rule holds under parallel calls (Priority: P1)

Several roles send at once. Besides the request, token and cost limits of MG-485, each call must also respect three
more rules: its retained context counts against the input-token limit, the per-call cost ceiling of the session's cost
policy, and the call breaker (after a set number of consecutive failed-after-send or uncertain calls the session
refuses new calls until a person resets it). All four are checked in the same atomic admission step, so racing calls
cannot slip past any of them.

**Why this priority**: AC-1; a rule checked outside the admission step can be bypassed by a racing call and spend real
money.

**Independent Test**: many threads reserve concurrently against a planted ledger with each rule set tight in turn; the
admitted count matches exactly what that rule allows, and the stored totals never exceed it.

**Acceptance Scenarios**:

1. **Given** an input-token limit of T and calls whose own input plus retained context is C each, **When** 4x(T/C)
   calls race, **Then** exactly floor(T/C) are admitted and the rest are refused with `ws.budget.exceeded`.
2. **Given** a per-call cost ceiling P, **When** racing calls ask for worst-case costs above and below P, **Then** every
   call above P is refused with `ws.budget.cost_policy` and none of them is counted or sent.
3. **Given** a breaker threshold of K and K-1 recorded consecutive failures, **When** one more failure is settled while
   other calls race to reserve, **Then** no reservation is admitted after the K-th failure is committed, refusals carry
   `ws.budget.breaker_open`, and only a person's explicit reset closes the breaker.
4. **Given** a workspace written before this feature (no retained-context, cost-policy or breaker fields), **When** it
   is opened and calls reserve, **Then** admission behaves exactly as in MG-485 (the old route).

---

### User Story 2 - Asking whether a multi-call plan can finish, separately from reserving one call (Priority: P1)

Before starting a plan of N calls (for example a full song with one call per section), the studio asks whether the
remaining budget can cover all N worst-case calls. This eligibility check reserves nothing and sends nothing. Reserving
each call is still the single-call admission step; passing the eligibility check never guarantees a later reservation,
and a failed reservation never leaves the plan half-reserved.

**Why this priority**: AC-2; today the only way to know is to reserve, which holds budget other roles may need.

**Independent Test**: a planted ledger with room for 3 of 5 planned calls answers "not eligible, 3 fit"; nothing is
stored; then 3 single reservations succeed and the 4th is refused.

**Acceptance Scenarios**:

1. **Given** remaining budget for 3 worst-case calls, **When** eligibility is asked for a plan of 5, **Then** the answer
   is "not eligible", names the binding limit and says 3 fit, and the ledger rows are byte-identical before and after.
2. **Given** an eligible plan, **When** another role reserves concurrently in between, **Then** a later single
   reservation may still be refused, with the ordinary refusal reason; no reservation is made on the plan's behalf.
3. **Given** many concurrent reservers and a limit, **When** all finish, **Then** every caller receives an answer
   (admitted or refused) within a bounded time, none waits forever, and a refused caller is never retried by the ledger
   (liveness).

---

### User Story 3 - After a limit, see what is uncertain and what music was kept (Priority: P2)

Parallel roles run until the session limit refuses further calls. The musician opens the budget view and sees two
separate lists: calls whose outcome is uncertain (charged at their reservation, no result known, never resent
automatically) and calls that completed and whose musical results were stored. Nothing is sent when the view opens.

**Why this priority**: AC-3; without it uncertain attempts and kept results are mixed in one total.

**Independent Test**: a planted session with completed attempts that have linked stored results, uncertain attempts and
refused calls; the view lists each in exactly one group.

**Acceptance Scenarios**:

1. **Given** a session stopped by a limit with 2 uncertain and 3 completed attempts with stored results, **When** the
   uncertainty view is read, **Then** it lists the 2 as uncertain and the 3 as retained, with the charge of each group.
2. **Given** a completed attempt with no stored result, **When** the view is read, **Then** it is listed as "completed,
   no retained result", not as retained.
3. **Given** the view is read, **When** it returns, **Then** no provider was contacted and no attempt changed state.

### Edge Cases

- Retained context larger than the input-token limit on its own: refused with `ws.budget.exceeded`; never truncated.
- Cost policy with an unknown price: refused with `ws.budget.cost_unknown` as in MG-485.
- Breaker threshold 0 means no breaker (old route); a negative threshold is refused with `ws.budget.limits`.
- A success settled between failures resets the consecutive count; refused (never sent) calls do not count.
- Breaker reset by anyone other than a person: refused with `ws.budget.not_permitted`.
- Eligibility for a plan of 0 calls or more than 10,000 calls: refused with `ws.budget.plan`.
- Uncertain attempts later reconciled by a person move to their settled group; the view reads stored state only.
- Crash recovery: attempts marked uncertain by `recoverInterrupted` count as failures for the breaker and appear in
  the view's uncertain group; recovery itself never sends or reserves.
- Mock providers: their attempts are labelled mock in the view and never counted as a real model's results.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reservation MUST carry an optional retained-context token count, added to its worst-case input tokens
  inside the same admission step; when absent it is zero (old route).
- **FR-002**: A session budget MAY carry a cost policy with a per-call worst-case cost ceiling; admission MUST refuse a
  call above it with `ws.budget.cost_policy` in the same admission step, before anything is sent.
- **FR-003**: A session budget MAY carry a call breaker threshold K; admission MUST refuse with `ws.budget.breaker_open`
  while the last K settled sent attempts of the session are all failed-after-send or uncertain, and the breaker MUST
  close only through an explicit reset by a person, recorded with an event.
- **FR-004**: The request, token, cost, cost-policy and breaker checks MUST all run inside the one write transaction of
  MG-485, so concurrent callers, threads or store handles cannot together pass any of them.
- **FR-005**: The ledger MUST offer a read-only multi-call eligibility check for a plan of N worst-case calls that
  stores nothing, reserves nothing and reports eligible or not, the binding limit, and how many calls fit.
- **FR-006**: Eligibility MUST never imply a later admission; single-call reservation stays the only admission step.
  For N = 1 on an unchanged ledger, eligibility MUST give the same verdict and refusal reason as `reserve` would.
- **FR-007**: Every concurrent reservation MUST return admitted or refused within a bounded time (no unbounded wait on
  the store: after at most 5 seconds of waiting it is refused with `ws.store.busy`); the ledger MUST NOT retry, resend
  or queue a refused call.
- **FR-008**: The ledger MUST offer a read-only uncertainty view of a session that groups its attempts as uncertain,
  completed with a retained musical result, completed without a retained result, failed, cancelled and open, with each
  group's charge and a mock label per attempt.
- **FR-009**: Stored fields added by this feature MUST be optional; a workspace without them MUST behave exactly as in
  MG-485, and the existing MG-485 tests MUST still pass unchanged.
- **FR-011**: The existing read-only `budget check` command MUST accept a planned-call count and report the eligibility
  answer. `budget check` and `provider send` MUST accept the retained-context token count of FR-001, name it in the answer
  when it is above 0, and refuse a value outside 0..1,000,000,000,000; without it their answers and stored rows stay as
  before. A new read-only `budget uncertainty` command MUST print the uncertainty view; `budget check` and
  `budget uncertainty` reserve, send and change nothing. The person-only `budget set` gains the guard fields and a `budget breaker-reset` command resets the breaker
  (FR-012); neither sends anything.
- **FR-012**: The cost policy and breaker threshold MUST be settable only by a person; a breaker reset MUST be an
  explicit person action recorded as a `budget.breaker_reset` event, after which the consecutive count restarts.
- **FR-010**: No new field may hold prompts, responses, credentials, account e-mail or paths; tests make zero outbound
  connections and use planted ledgers only.

### Key Entities

- **Cost policy**: per-session per-call worst-case cost ceiling (integer micro-units, currency of the budget).
- **Call breaker**: per-session threshold K, the consecutive failure count derived from stored attempts, and reset
  events by a person.
- **Plan eligibility**: N calls of one worst-case shape; answer = eligible, binding limit, calls that fit.
- **Uncertainty view**: grouped attempts of one session with group charges; a retained result is a stored musical
  output linked to the attempt through its request-journal intent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 concurrent-reservation runs per rule (tokens with retained context, cost policy, breaker), the
  admitted count equals the allowed count every time and no stored total exceeds a limit.
- **SC-002**: An eligibility check leaves the ledger byte-identical in 100% of runs and reports the correct fit count.
- **SC-003**: With 64 racing reservers, every caller gets an answer within 5 seconds.
- **SC-004**: The uncertainty view puts every attempt of a planted session in exactly one group (0 missing, 0 duplicated).
- **SC-005**: All existing MG-485 tests pass unchanged, and an MG-485-era workspace gives identical admissions.

## Traceability

- AC-1 → User Story 1, FR-001..FR-004, FR-012, SC-001. AC-2 → User Story 2, FR-005..FR-007, SC-002, SC-003.
  AC-3 → User Story 3, FR-008, FR-011, SC-004. Old route → FR-009, SC-005.

## Assumptions

- Retained context is supplied by the caller as a token count; the ledger does not measure conversation text.
- "Retained musical result" means a stored output linked to the attempt's request-journal intent (MG-494 linkage);
  attempts with no intent link are "completed, no retained result".
- The breaker counts only sent attempts (failed-after-send, uncertain, completed); refused and failed-unsent are skipped.
- Studio display of the view is a GUI split for the studio window slot; this feature delivers the core ledger, the
  view data and a CLI read-out.
