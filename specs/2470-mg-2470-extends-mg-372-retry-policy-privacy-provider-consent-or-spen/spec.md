# Feature Specification: MG-2470 Take history for retried requests (extends MG-372 Retry policy)

**Feature Branch**: `feat/spec-ahead-3` (spec directory `2470-mg-2470-extends-mg-372-retry-policy-privacy-provider-consent-or-spen`)

**Created**: 2026-12-22

**Status**: Implemented on `feat/r7-g012-privacy`; corrected against the code of 2026-12-22 before it was built

**Input**: User description: "MG-2470 Extends MG-372 Retry policy (privacy, provider, consent or spend). Rule-8 addition to the
passed MG-372 (source R8-197; codex-wave-009:433, :435). Residual acceptance after MG-372: AC-1 take-history display; one
candidate record; nothing applied before acceptance. Drafted: show each attempt of a retried request in a take history.
Test backlog.r8_197.ac01 [fail: planted: MG-372 behaviour reverted to its passed state, so this ask fails]."

**Extends**: MG-372 (pass). MG-372 already records every retry as a new numbered attempt linked to its predecessor, with its
own reservation and decision. What it does not give the musician is one place that shows those attempts together for a
role task, and it does not assert that a retried request ends in a single candidate that stays unapplied until accepted.
This feature adds only that residual; MG-372's classification, bounds and accounting are unchanged.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and
323), not owner approvals.

- Q: When one task made several separate requests (not retries of each other), how are they shown? → A: As separate
  chains in the order of their first take; take numbers restart at 1 in each chain, and the one-candidate rule applies
  per chain.
- Q: How many chains does one history show? → A: At most 100 chains per task, oldest first; beyond that the history is
  marked truncated with the number left out (never silently cut).
- Q: Which proposal states are shown? → A: The existing proposal states of the workspace (pending, approved, rejected,
  stale, superseded) as stored; an unknown stored state is shown as "not recorded".
- Q: What is the command-line form? → A: `midigenesis_ws take-history <project> [--task <task-id>] [--json]`, read-only; JSON schema
  `mg.take_history/1`.
- Q: Who may read the take history? → A: Any actor that may open the project read-only; reading never needs consent
  because nothing is sent.

- Q: How does a person learn the task id? → A: No command prints task ids today. The command without a task therefore
  lists the tasks of the song that made requests, with their role and number of takes.
- Q: The first request failed with a server error 503: automatic or by the person? → A: MG-372 classes a 503 as unknown
  delivery and asks the person, so the person makes that retry; only failures proven unsent or a rate limit retry by
  themselves. The history shows whichever was recorded.
- Q: What is shown for the cost of a take on the provider ledger whose price is unknown? → A: "unknown", never zero.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every take of a retried request (Priority: P1)

A role task (for example the bass role) asked a provider for a part. The first request failed with a server error, the
musician retried it, and the second request succeeded. The musician opens the take history of that task and sees both
takes, oldest first: take 1 failed (class, decision, what it counted against the budget), take 2 is a retry of take 1,
made by the musician, and it produced the candidate. Nothing is hidden: the number of takes shown equals the number of
requests recorded.

**Why this priority**: The retry policy's promise is "no hidden duplicate charges"; the take history is how the person
sees that promise kept.

**Independent Test**: In a planted project with a mock provider that answers 503 then a valid result, run the task with
the retry policy (the person retries the 503), then read the take history: two rows, numbered 1 and 2, row 2 names row 1
as its predecessor, the counted costs add up to the session's journal total for that task, and only row 2 is marked as the one with the
candidate.

**Acceptance Scenarios**:

1. **Given** a task whose chain has three attempts (503, 503, success), **When** the take history is read, **Then** it
   lists three takes numbered 1..3 oldest first, each with its failure class or "succeeded", its retry decision, its
   counted cost and its predecessor link.
2. **Given** an uncertain attempt that the musician retried after acknowledging a possible double charge, **When** the
   take history is read, **Then** the retry take names the person as the one who retried and the uncertain take stays
   counted.
3. **Given** a stored project written before this feature, with tasks that were never retried, **When** the take
   history is read, **Then** each task shows a one-take history and the project is not changed by reading it.

---

### User Story 2 - A retried request gives exactly one candidate, and nothing changes until I accept it (Priority: P1)

However many takes a request needed, the musician gets at most one candidate from it: the result of the take that
succeeded. That candidate stays a pending proposal; no branch, track or note changes until the musician accepts it.

**Why this priority**: Two candidates from one request, or a result applied on its own, would break the approval rule.

**Independent Test**: After the run of story 1, the project holds exactly one candidate record and one pending proposal
for the task, every branch head is unchanged, and the take history marks the proposal as "pending"; after the person
accepts it, the take history marks it "approved".

**Acceptance Scenarios**:

1. **Given** a chain with a failed take and a succeeded take, **When** the run ends, **Then** exactly one candidate
   record exists for the task and it belongs to the succeeded take.
2. **Given** that run, **When** the branch heads are compared with those before the run, **Then** they are identical
   until the person accepts the proposal.
3. **Given** a planted fault that records a receipt for a failed take too, **When** the take history is read, **Then**
   it reports the task as inconsistent (more than one candidate) instead of showing two candidates.

---

### Edge Cases

- A chain that ended in "retries exhausted", "budget refused" or a pause: the history shows every take and no candidate.
- An attempt that was recorded but never sent (admission refused, cancellation): shown as "never sent", counting nothing.
- A task with more than 100 chains: the first 100 are shown and the history is marked truncated with the count left out.
- A task id that does not exist: a refusal `ws.take_history.not_found` naming the task, not an empty history.
- A chain longer than the hard maximum or a cyclic link in a damaged project: reported inside the history as `ws.take_history.damaged_chain`, never looped.
- A read-only or newer-schema project: the history is still read-only and never writes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide a take history for one role task: every recorded attempt of the task's request
  chain(s), oldest first, each with its take number, outcome (succeeded, failure class, never sent, uncertain), retry
  decision, counted cost, the take it retried, and the actor who asked for the retry (automatic or person).
- **FR-002**: The take numbers and predecessor links MUST be those of the MG-372 chain (from the journal's retry links);
  the take count MUST equal the number of recorded attempts for the task.
- **FR-003**: The counted costs shown MUST be the journal's own counted amounts (the reported cost when known, otherwise
  the reservation; zero only for attempts proven unsent; "unknown" when the provider ledger holds the take without a price), so their sum equals the task's share of the session total.
- **FR-004**: The take history MUST show at most one candidate per chain, attached to the take that succeeded, with the
  proposal state (pending, approved, rejected, stale or superseded).
- **FR-005**: When a chain has more than one candidate record, or a candidate on a take that did not finish, the take history MUST report the task as inconsistent with
  the diagnostic code `ws.take_history.inconsistent` and MUST NOT present either candidate as the result.
- **FR-006**: Reading the take history MUST NOT change the project: no row, event, branch head or file is written.
- **FR-007**: A retried request MUST NOT apply anything to a branch before the person accepts its proposal; the feature's
  test MUST prove branch heads are unchanged after a retried run until acceptance.
- **FR-008**: Projects written before this feature MUST read unchanged: a task with no retry links shows one take; a
  missing stored field (for example no retry decision event) shows "not recorded" rather than a guessed value.
- **FR-009**: The take history MUST be available through the workspace command line as the read command
  `midigenesis_ws take-history <project> [--task <task-id>] [--json]`, with a plain text and a JSON form; the JSON form MUST carry the
  schema name `mg.take_history/1`.
- **FR-014**: Without a task the command MUST list the tasks that made at least one request (id, role, number of takes).
- **FR-012**: A task with several independent requests MUST show one chain per request, oldest first, with take numbers
  restarting at 1 per chain, at most 100 chains, and a truncation mark with the count left out when there are more.
- **FR-010**: The take history MUST never contain a prompt, a response, a key, a credential or a file path; only ids,
  numbers, classes, decisions and fixed explanations.
- **FR-011**: Tests MUST use mock or scripted providers only: no provider call, no spend, and a mock result MUST NOT be
  labelled as a real model.
- **FR-013**: Reading the largest allowed history (100 chains of 10 takes) MUST finish within 1 second on a developer machine.

### Key Entities

- **Take**: one recorded attempt of a role task's request: take number, attempt id, outcome, retry decision, counted cost,
  predecessor take, retry actor.
- **Take history**: the ordered takes of one task plus its single candidate (if any) and that proposal's state, or an
  inconsistency report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every planted chain (1, 2, 3 and 6 takes), the take history lists exactly as many takes as requests were
  recorded, in order, with no gaps.
- **SC-002**: The sum of counted costs in the take history equals the journal's counted total for the task in 100% of the
  planted chains.
- **SC-003**: Every retried run in the tests leaves exactly one candidate and zero changed branch heads until acceptance.
- **SC-004**: Reading the take history of a stored older project leaves its content hash unchanged.
- **SC-005**: The planted fault "MG-372 behaviour reverted" (successor attempts no longer linked) makes the feature's
  acceptance test fail.

## Assumptions

- "Take" means one attempt of a role task's request, as recorded by MG-340/341/372; it is not a recording take.
- The studio panel that shows the take history is a split for the studio window slot (see Notes); this feature covers the
  Qt-free core read model and the workspace command line.
- Acceptance and rejection of proposals reuse the existing proposal decision path; this feature only reads their state.
- The CHART and the metric registry are not touched (decision 325).

## Notes

- Proposed split: MG-2470-gui, the studio take-history panel on the task card (studio window slot), reading this
  feature's read model.
- Size estimate: about 2-3 hours (read model, CLI verb, one standalone check with planted faults).
