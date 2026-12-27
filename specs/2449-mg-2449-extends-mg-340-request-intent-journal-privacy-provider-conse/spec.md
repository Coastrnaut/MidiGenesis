# Feature Specification: Allowance reasons and a request history that keeps recovered and retried answers apart (MG-2449)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2449-mg-2449-extends-mg-340-request-intent-journal-privacy-provider-conse`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2449 (R8-176; units CX016-0231, CX016-0232, CX016-0291, codex-wave-009:297), a rule-8 addition to the
passed MG-340 request intent journal, started under owner decisions 311 and 323. AC-1: show the reason a role's
allowance was clamped, at the role budget. AC-2: in the per-task answer history (take history), mark an answer
recovered after a restart apart from a retry's answer. AC-3: request, response, candidate and edit tracked separately
after reopen (residual of CX013-0139). AC-4: the dispatch crash test also exercises the presentation order of that
history (residual of R-IDEA-6136); optional raw-transcript encryption is out of scope.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the journal know an answer crossed a restart? → A: The attempt went through the journal's own recovery
  (MG-339/340 `recover()` marked it uncertain with an `attempt.uncertain` event). Its late answer is recorded through a
  new explicit recovered-receipt route that accepts only such an uncertain attempt, moves it to completed and the task
  from uncertain to waiting for review (system reconcile move of MG-357), and stores the route `recovered`. No open
  marker is added.
- Q: Where may a recovered answer come from? → A: Only from response bytes the caller already holds locally (a stored
  raw response or a replay-cache entry written before the crash); the journal never fetches, resends or contacts a
  provider, and recovery itself still records nothing but the uncertain mark.
- Q: Is the journal limit part of the stored allowance? → A: No; it is passed per intent (MG-340), so the allowance
  query takes it as an optional argument. Without it the journal bound is absent and only the role and session
  remainders count.
- Q: Which dimension does the headline reason name when several bind? → A: The reason is reported per dimension
  (requests, input tokens, output tokens, cost); the headline names the first clamped dimension in that order, and the
  sentence lists every clamped one.
- Q: What does the edit fact show for a candidate that was not applied? → A: `pending` (proposal pending), `applied`
  with the decision and resulting version, `rejected` with the decision, or `not_applied` with the proposal status
  (stale or superseded); `none` when there is no candidate.

## Background

MG-340 makes every request to a provider durable before it is sent: an intent (task, attempt id, billable flag, request
digest, reservation) and a dispatch mark, both committed before the sender runs, and a restart never sends anything by
itself. Three things a musician needs after that are missing:

- When a role's request is refused or reserved for less than the role's own limit would allow, nothing says why. The
  role's allowance is in fact the smallest of three numbers - what is left of the role budget, what is left of the
  session budget, and the journal limit the caller passed - but the role budget only shows the role's own remainder.
- The answers a task received are not listed as a history. An answer that arrived for a request that was in flight when
  the app was killed (recovered after the restart) and an answer to an explicit retry look the same, so a musician can
  take a recovered answer for the retry they asked for, or count one paid request twice.
- After a reopen, the request, whether a response arrived, the candidate made from it and the edit applied to the song
  are only reachable through separate tables; nothing shows them side by side per attempt, and the crash test checks
  the journal state but not the order in which the history presents it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The role budget says why a role's allowance is smaller than its limit (Priority: P1)

A musician gives the arranger role a budget of 2.00 USD in a session of 5.00 USD. Other roles have already used 4.40
USD. When the role budget is read, the arranger's allowance is shown as 0.60 USD, with the reason: "clamped by the
session budget: 0.60 USD left of 5.00 USD (role budget has 2.00 USD left)". When a request of the arranger is refused,
the refusal names the same reason.

**Why this priority**: AC-1; without the reason the musician raises the role limit and the next request is refused
again.

**Independent Test**: planted ledgers where each of the three bounds is the smallest in turn; the role allowance and the
refusal name that bound, and the numbers of all three.

**Acceptance Scenarios**:

1. **Given** a role remainder larger than the session remainder, **When** the role allowance is read, **Then** the
   allowance equals the session remainder and the reason is `session` with both remainders shown.
2. **Given** a journal limit smaller than both budget remainders, **When** an intent of that role is refused,
   **Then** the refusal carries reason `journal_limit`, the limit and the request's reservation; nothing is reserved or
   sent.
3. **Given** a role remainder that is the smallest, **When** the allowance is read, **Then** the reason is `none`
   (not clamped: the role's own limit binds) and no clamp sentence is shown.
4. **Given** a role with no role budget, **When** the allowance is read, **Then** the allowance is the session
   remainder with reason `no_role_budget`.
5. **Given** MG-340 behaviour reverted (the allowance read returns the role remainder only), **When** test
   `backlog.r8_176.ac01` runs, **Then** it fails.

---

### User Story 2 - A recovered answer is never shown as a retry's answer (Priority: P1)

A request was in flight when the app was killed. After the reopen the musician retries it. Later the answer of the
first request still lands (for example from a stored response). The task's request history lists two attempts: the
first, marked "recovered after a restart", and the retry, marked "retry 2 of the chain". Each has its own answer, its
own charge and its own candidate; neither replaces the other.

**Why this priority**: AC-2; mixing them hides a possible duplicate charge and can apply the wrong take.

**Independent Test**: a planted workspace with a first attempt dispatched before a simulated restart whose receipt is
recorded after it, a person's retry of it with its own receipt, and an ordinary first answer on another task; the
history labels each answer `recovered`, `retry` or `first`.

**Acceptance Scenarios**:

1. **Given** an attempt dispatched before a restart, marked uncertain by recovery, whose locally held answer is then
   recorded through the recovered-receipt route, **When** the history is read, **Then** its answer is labelled
   `recovered` and the attempt's charge follows the MG-485/340 rule for its final state.
2. **Given** a retry attempt (linked to its predecessor), **When** its answer arrives, **Then** it is labelled `retry`
   with its number in the chain and the attempt it retries, even when the predecessor's answer was also recovered.
3. **Given** a recovered retry (a retry whose own receipt crossed a restart), **When** the history is read, **Then** it
   carries both marks, `retry` and `recovered`, never only one.
4. **Given** MG-340 behaviour reverted (no origin recorded), **When** test `backlog.r8_176.ac02` runs, **Then** it
   fails.

---

### User Story 3 - After a reopen, request, response, candidate and edit stand apart per attempt (Priority: P2)

After a reopen the musician reads a task's history. Each attempt shows four separate facts: the request (digest,
billable, dispatched or not), the response (none, incomplete, complete), the candidate made from it (if any) and the
edit it led to in the song (the decision and the resulting version, if any). Missing facts are shown as missing, never
inferred from another attempt.

**Why this priority**: AC-3; "an answer arrived" is not "the song changed".

**Independent Test**: a planted workspace, closed and reopened, with attempts in each combination (sent with no
response; response with no candidate; candidate pending; candidate approved into a version); each row shows exactly its
own facts.

**Acceptance Scenarios**:

1. **Given** an approved candidate, **When** the history is read after reopen, **Then** the attempt's row names the
   request digest, response complete, the candidate id and the resulting version id.
2. **Given** a response that failed validation, **When** the row is read, **Then** response is complete or incomplete,
   candidate is none and edit is none.
3. **Given** a pending candidate, **When** the row is read, **Then** edit is none (pending), not applied.

---

### User Story 4 - The crash test checks what the history shows and in which order (Priority: P2)

The existing MG-340 kill-point crash test (child process killed after the intent, after the dispatch mark and after the
simulated send) also reads the history after reopening and checks its order and labels.

**Why this priority**: AC-4; the journal state was tested, its presentation was not.

**Independent Test**: at each kill point, the reopened history lists attempts oldest first by creation time (attempt id
as tie-break), each retry directly after the attempt it retries in its chain, with the expected labels.

**Acceptance Scenarios**:

1. **Given** a kill after the dispatch mark and a person's retry after reopen, **When** the history is read, **Then**
   the order is first attempt (uncertain), then its retry, and the request log still has 0 added requests from reopen.
2. **Given** reading the history twice, **When** compared, **Then** both reads are identical and nothing was written.

### Edge Cases

- A task with no attempts: empty history, not an error.
- A chain longer than the MG-372 hard maximum or a cyclic chain: the history refuses with `ws.retry.chain`, as MG-372.
- An answer received through the ordinary route (no recovery in between): `first` (or `retry`), never `recovered`.
- The recovered route for an attempt that is not uncertain, already has a candidate, or was abandoned by the person:
  refused with `ws.journal.state`; nothing is written.
- Records written before this feature (no origin field): for an attempt with a received answer the history derives
  `retry` from the retry link and `first` otherwise and marks the origin `not_recorded`; it never claims `recovered` for them (old route).
- Two equal remainders: the role binds, reason `none` (a session or journal clamp is named only when strictly smaller).
- Unknown cost in a remainder: the allowance is shown as an upper bound, the reason still named.
- Unlimited budgets (limit 0): an unlimited bound never clamps; all unlimited gives allowance `unlimited`, reason `none`.
- Mock or replay attempts: labelled mock in the history and never counted as a real model's answer.
- A read-only workspace: the history and the allowance can be read; nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A read-only role allowance query MUST return, for a session budget and a role, the role remainder, the
  session remainder, the optional journal limit remainder, the effective allowance (their minimum over limited bounds)
  and the reason: `none`, `session`, `journal_limit` or `no_role_budget`, per money and token dimension that binds.
- **FR-002**: A refused intent (journal budget refusal, MG-341 retry budget refusal or linked ledger refusal) MUST carry the same reason code and the
  numbers of every bound in its error message (and a `reason` field in CLI JSON); codes stay as in MG-340/485;
  nothing is reserved or sent.
- **FR-003**: The role budget read-out (the role allowance query and the studio CLI `budget allowance` command) MUST
  show the effective allowance and, when clamped, one plain sentence naming the binding bound; the cost and token
  view's rows are unchanged (their studio panel display is the GUI split).
- **FR-004**: Recording a receipt MUST record the answer's route in the same transaction: `dispatched` for the MG-339
  route and `recovered` for a new explicit recovered-receipt route that accepts only an attempt marked uncertain by
  recovery (refused otherwise with `ws.journal.state`), moves it to completed and its task through the system reconcile
  move. The answer's origin is `first` or `retry` (chain number and predecessor, from the retry link) plus the
  `recovered` mark when the route is `recovered`. The recovered route never fetches or sends; its bytes come from the
  caller. A recovered answer's proposal stays pending for the person, like every MG-339 receipt; the person still
  decides. Its charge follows the MG-340 counted rule for a completed attempt (known cost, else the reservation); an
  attempt linked to a provider ledger row keeps the ledger row's own charge, which stays at its reservation.
- **FR-005**: A read-only per-task request history MUST list every attempt with its origin labels, its outcome (MG-341
  name), its charge, a mock flag, and four separate facts: request (digest, billable, dispatched time), response state,
  candidate (id or none) and edit (decision and resulting version, or none / pending).
- **FR-006**: The history MUST be ordered by retry chain: chains in creation order of their first attempt, each chain
  oldest first; ties broken by attempt id. Two reads with no write between them MUST be identical.
- **FR-007**: Reading the history or the allowance MUST NOT write, send, dispatch, retry or resolve anything.
- **FR-008**: The MG-340 crash test MUST, at every kill point, read the history after reopen and check its order and
  labels, in addition to its existing request-log count.
- **FR-009**: Stored fields added by this feature MUST be optional; records without them MUST read as in MG-340 with
  origin `not_recorded` (never `recovered`), and the existing MG-340/341 tests MUST pass unchanged.
- **FR-010**: New fields and outputs MUST hold ids, codes, digests and numbers only - no prompts, responses,
  credentials, account e-mail or paths. The edit fact is `none`, `pending`, `applied` (decision, version), `rejected`
  (decision), `not_applied` (stale or superseded) or `unknown` (decision not found within the newest 10,000). Tests make zero outbound connections and use planted workspaces and the local
  stand-in sender only.
- **FR-011**: The studio CLI MUST offer read-only `requests history` (per task) and `budget allowance` (per session and
  role) commands; both send and change nothing.

### Key Entities

- **Role allowance**: role, session label, the three remainders, effective allowance, reason, upper-bound flag.
- **Answer origin**: first or retry (chain number, predecessor) plus an optional recovered mark (the open it crossed).
- **History row**: attempt, origin, outcome, charge, mock flag, request, response, candidate, edit.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every planted bound combination (role, session, journal limit, no role budget, all unlimited) the
  reason and allowance are correct in 100% of cases, and every refusal names its bound.
- **SC-002**: In the planted recovered-plus-retry workspace, 0 answers are mislabelled and 0 recovered answers are shown
  as a retry's answer.
- **SC-003**: After reopen, 100% of history rows show exactly their own request, response, candidate and edit facts.
- **SC-004**: At every crash kill point the history order and labels match the expected list, and reopening adds 0
  requests.
- **SC-005**: All existing MG-340/341 tests pass unchanged, and a pre-feature workspace reads with origin
  `not_recorded` only.

## Traceability

- AC-1 → User Story 1, FR-001..FR-003, FR-011, SC-001. AC-2 → User Story 2, FR-004, FR-005, SC-002.
  AC-3 → User Story 3, FR-005, SC-003. AC-4 → User Story 4, FR-006, FR-008, SC-004. Old route → FR-009, SC-005.

## Assumptions

- "Take history" is the per-task list of request attempts and their answers; the studio window display is a GUI split
  for the studio window slot. This feature delivers the core read, the stored origin and a CLI read-out.
- "Restart" means the attempt went through the journal's recovery on reopen (it was marked uncertain).
- Optional raw-transcript encryption is owned by the DPAPI transcript features and is out of scope.
- Remainders use the MG-485 charge rule, so the allowance can never disagree with admission.
