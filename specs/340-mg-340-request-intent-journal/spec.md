# Feature Specification: MG-340 Request intent journal

**Feature Branch**: `worktree-agent-a1c82768e324ac8e8` (spec directory `340-mg-340-request-intent-journal`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-340 Request intent journal: Persist task and request attempt ID plus budget reservation before dispatch. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No request without recorded intent; no duplicate dispatch on restart. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Commit protocol and recovery" item 1 (before a request commit the task, base
revision, consent policy reference, attempt id and budget reservation; mark dispatch intent durably; exactly-once
remote requests cannot be guaranteed without provider support, so a crash around dispatch is conservatively
uncertain) and item 4 (no automatic network on reopen; pause paid requests when critical persistence fails); section 6
(budgets persisted across restart; unknown usage labelled unknown; conservative reservation for uncertain outcomes; no
hidden duplicate charges); MG-337 save tracker; MG-339 attempts and recovery. Lead coordination: the schema change is a
new migration numbered 0005, independent of the provider-budget migrations 0002-0004.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified; the migration number follows the lead's coordination message (0005).

- Q: Which migration version and what may it touch? → A: Migration 0005 (`user_version` 5) adds one STRICT table
  `request_journal` keyed by attempt id (foreign key to attempts) plus one index; it does not alter 0001 tables, so it
  is independent of the provider-budget migrations 0002-0004. On this branch the list is {1, 5}; the adapter applies
  and verifies migrations by version, not by position.
- Q: What exactly is hashed into the request digest? → A: The caller passes the SHA-256 hex of the exact request bytes
  it will send (after consent and minimization); the journal validates the format only and never sees the body.
- Q: Does a cancelled, never-dispatched attempt keep its reservation? → A: No; it is released. A dispatched attempt
  keeps counting its reservation (or its known cost) whatever happens later, because it may have been billed.
- Q: How does the crash test count requests? → A: The child's stand-in sender appends one line per send to a request
  log file and flushes it before printing READY; the parent counts lines before and after reopening and recovery.
- Q: Who may record intents and dispatch? → A: The orchestration layer on behalf of a task; the journal itself has no
  actor rules beyond MG-341's resolution rules. Agents never call the provider directly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing is sent that was not first written down (Priority: P1)

Before any role sends a request to Claude, local Qwen or another provider, the app durably records which task it is,
a new attempt id, whether it may cost money, a digest of the exact request and the budget it reserves. Only after
that record is saved may the request be sent, and the send itself is first marked as "dispatched".

**Why this priority**: Without a recorded intent a crash could hide a paid request or lead to sending it twice.

**Independent Test**: Try to send without a recorded intent (refused, the sender is never called); record an intent
with a failing store (refused, the sender is never called); record an intent and dispatch it (sender called exactly
once).

**Acceptance Scenarios**:

1. **Given** a task, **When** an intent is recorded, **Then** the attempt (state intent), its journal entry (billable,
   request digest, reservation) and an event are committed together before anything is sent.
2. **Given** an intent, **When** dispatch begins, **Then** the attempt is marked dispatched and committed before the
   sender runs; the sender receives a permit naming the attempt and digest.
3. **Given** the store cannot commit, a persistence failure is active, or the reservation would exceed the budget,
   **When** an intent is requested, **Then** it is refused and no request can be sent.

---

### User Story 2 - Restarting never sends twice (Priority: P1)

If the app is killed at any point around sending, reopening it never sends anything by itself, and an attempt that was
already marked dispatched can never be dispatched again; only an attempt that was recorded but never sent can be sent,
and only once, after the musician chooses to.

**Why this priority**: Duplicate paid requests after a crash are a direct cost to the musician.

**Independent Test**: Kill a child process (TerminateProcess) right after the intent commit, right after the dispatch
mark, and right after the simulated send; reopen and compare the number of requests in a request log.

**Acceptance Scenarios**:

1. **Given** a kill after the intent commit, **When** the workspace reopens and recovers, **Then** the attempt is still
   "intent" (never sent), the request log is empty, and one explicit dispatch sends exactly once; a second dispatch is
   refused.
2. **Given** a kill after the dispatch mark (before or after the actual send), **When** the workspace reopens and
   recovers, **Then** the attempt is uncertain, the request log count is unchanged by reopening, and every further
   dispatch of that attempt is refused.

---

### User Story 3 - Budget reservations survive restart (Priority: P2)

Reserved and spent amounts are recomputed from durable records after a restart, so a crash cannot reset a budget.
Unknown usage is counted at its reservation; known usage at its reported cost.

**Independent Test**: Record intents up to a limit, restart (reopen), and see a new intent above the limit refused.

**Acceptance Scenarios**:

1. **Given** reservations recorded before a restart, **When** budget usage is computed after reopening, **Then** it
   equals the sum computed before.
2. **Given** an attempt that was never dispatched and is cancelled, **When** usage is computed, **Then** it no longer
   counts; an attempt that was dispatched counts at its reservation until known usage replaces it.

### Edge Cases

- Intent for a missing task, a negative reservation, a malformed digest: refused (`ws.journal.invalid`/`not_found`).
- Intent while the save tracker reports a failed critical save: refused (`ws.journal.persistence`).
- Dispatch of an attempt in any state other than intent: refused (`ws.journal.state`), sender not called.
- Sender failure after the dispatch mark: the attempt stays dispatched (outcome unknown); the caller records a failure
  or receipt; recovery treats it as uncertain after a restart.
- Read-only workspace: intents refused.
- Existing workspaces created before this feature: upgraded by the new migration without data loss.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recording an intent MUST commit, in one transaction, an attempt in state intent with its reservation, a
  journal entry (billable flag, request digest = SHA-256 hex of the exact request bytes, optional retry-of attempt) and
  an `attempt.intent` event.
- **FR-002**: Beginning a dispatch MUST move the attempt from intent to dispatched (compare-and-set), record the
  dispatch time in the journal entry and an `attempt.dispatched` event, and commit before any request is sent.
- **FR-003**: The only way to obtain the permit a sender needs MUST be a successful dispatch mark; a dispatch helper
  MUST call the sender only after the mark committed and never otherwise.
- **FR-004**: An attempt that is not in state intent MUST NOT be dispatched (no duplicate dispatch), including after a
  restart.
- **FR-005**: Reopening a workspace and running recovery MUST NOT send or dispatch anything; dispatched attempts
  without a committed result become uncertain (MG-339); attempts in state intent stay intent.
- **FR-006**: Budget usage for a session MUST be computed from durable records: intent, dispatched and uncertain
  attempts count their reservation; completed and failed attempts count known cost or, if unknown, their reservation;
  cancelled attempts count their reservation only if they were ever dispatched.
- **FR-007**: An intent whose reservation would raise the session's usage above a given limit MUST be refused
  (`ws.journal.budget`).
- **FR-008**: When a save tracker is attached and reports critical persistence unavailable, intents MUST be refused
  (`ws.journal.persistence`).
- **FR-009**: The schema change MUST be a new migration (version 5, pinned by SHA-256) that adds only a journal table
  keyed by attempt id; existing databases MUST upgrade in place; migration 0001 is unchanged.
- **FR-010**: No credentials, request bodies, keys or paths are stored; only the request digest.

### Key Entities

- **Journal entry**: attempt id, billable, request digest, retry-of attempt, dispatched-at time, response state and
  resolution fields (used by MG-341), times.
- **Dispatch permit**: attempt id, request digest; obtainable only from a committed dispatch mark.
- **Budget usage**: reserved, spent-known and counted totals for a session.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 sender invocations without a committed intent and dispatch mark across all negative tests.
- **SC-002**: In 100% of kill points, reopening plus recovery adds 0 requests to the request log, and an attempt
  marked dispatched is never dispatched again.
- **SC-003**: Budget usage after reopening equals usage before the kill in 100% of runs.
- **SC-004**: Existing workspace tests, upgraded databases and the independent oracles pass.

## Assumptions

- The sender in tests is a local stand-in that appends to a request log file; no provider is contacted (offline rules).
  Wiring the provider factory to require a dispatch permit belongs to the provider routing and orchestration features
  (MG-482 onward, MG-357 onward); this feature provides the journal and the permit type.
- Exactly-once delivery is not claimed: a crash after the dispatch mark leaves the outcome unknown (uncertain), which is
  why a re-send needs an explicit user choice (MG-341).
- Budget scope is the task's session; currency is micro-units of the provider profile's billing unit (opaque).
- Process kill only; no power-cut claim.

## Non-goals

- Provider adapters, consent prompts, payload inspection (existing MG-486/MG-487 features).
- The user-facing retry/abandon choice (MG-341).
