# Feature Specification: MG-357 Task lifecycle

**Feature Branch**: `357-mg-357-task-lifecycle`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-357 Task lifecycle: Define queued, ready, running, waiting approval, succeeded, failed, cancelled, interrupted and uncertain states for durable orchestration tasks (autocreator.md section 6/9). Acceptance: Allowed transition table and invalid transition tests. Qt-free model, deterministic transition table, restart rule (running becomes interrupted, or uncertain when a dispatch may have been sent), projection onto the existing tasks.status column, transition records with actor and reason. Dependency MG-356 (sequencing predecessor only)."

**Dependency and divergence**: MG-356 is the conservative sequencing predecessor in autocreator.md section 9. This feature is a self-contained lifecycle contract and does not use any MG-356 output. It is built in parallel on a worktree under section 7 ("parallelize only independent work after shared contracts"). The divergence is recorded here and in the plan.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (round 3 agent rules). None of them is an owner approval.

- Q: Does a user rejection have its own state? → A: No. The nine states are fixed by the plan. A rejection is waiting_approval→failed with reason "rejected", and the user can retry it (failed→queued).
- Q: Which states are final? → A: Only succeeded and cancelled. Failed, interrupted and uncertain wait for a user decision.
- Q: Can the system requeue an interrupted or uncertain task on reopen? → A: No. Requeue from interrupted, uncertain or failed is user-only (explicit Resume or retry authorization). No automatic network on reopen.
- Q: How does an uncertain dispatch resolve when a committed candidate is found? → A: The system may move uncertain→waiting_approval (reconciliation). It may never move uncertain→succeeded or queued.
- Q: Where is a task's state stored? → A: Not in this feature. This feature is the pure contract: table, actors, restart rule, records, history check and status projection. MG-359 persists states and records. Until then, nothing in the workspace changes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Honest task progress (Priority: P1)

A musician runs a song session in which composer roles do work as tasks. Each task shows one of nine states: queued, ready, running, waiting approval, succeeded, failed, cancelled, interrupted or uncertain. A task only moves between states along a fixed table of allowed moves, so the progress map never shows a state the work did not reach (no invented progress, autocreator.md section 6).

**Why this priority**: Every later orchestration feature (task DAG, session restore, assignment, progress map, retry) relies on one shared and checked state vocabulary.

**Independent Test**: Run every (from, to) pair of the nine states through the lifecycle check. Exactly the pairs in the allowed table are accepted, and every other pair is refused with a typed error.

**Acceptance Scenarios**:

1. **Given** a queued task, **When** its prerequisites are satisfied, **Then** it may move to ready. It may not move straight to running, succeeded or waiting approval.
2. **Given** a running task, **When** a validated candidate needs review, **Then** it moves to waiting approval. **When** the work finishes and nothing needs review, **Then** it moves to succeeded.
3. **Given** a succeeded or cancelled task, **When** any move is requested, **Then** it is refused, because those states are final.
4. **Given** any state, **When** a move to the same state is requested, **Then** it is refused, because a self-move would record a transition that did not happen.

---

### User Story 2 - Human control over approval, retry and resume (Priority: P1)

Only the musician approves results, retries failures, resumes interrupted work and authorizes a retry of an uncertain (possibly charged) request. The system and agents can never do those moves for them (autocreator.md sections 5 and 6: explicit retry authorization, no hidden duplicate charges, no automatic network on reopen).

**Why this priority**: The cost and approval rules are approved Round 3 decisions. A lifecycle that lets automation make these moves would break them.

**Independent Test**: Attempt each user-only move as the system and as an agent role. Each attempt is refused with `orch.task.actor`. The same move by the user is accepted.

**Acceptance Scenarios**:

1. **Given** a task waiting approval, **When** an agent asks to move it to succeeded, **Then** the move is refused. **When** the user does, **Then** it is accepted.
2. **Given** an uncertain task, **When** the system asks to requeue it, **Then** the move is refused. **When** the user explicitly retries, **Then** the task becomes queued.
3. **Given** an interrupted task, **When** the system asks to requeue it on reopen, **Then** the move is refused. Only the user's Resume requeues it.

---

### User Story 3 - Conservative state after a crash or restart (Priority: P2)

After the app stops unexpectedly, no task may still claim to be running. A task that was running becomes interrupted. If a provider request may already have been sent for it (dispatch intent recorded), it becomes uncertain instead, because the request may have been processed and charged (autocreator.md section 5, commit protocol step 1).

**Why this priority**: Restart honesty is needed for session reconstruction (MG-359). It is a pure rule, so it belongs in this contract.

**Independent Test**: Apply the restart rule to every state, with and without a recorded dispatch intent. Only running changes: to interrupted without intent, to uncertain with intent. Every other state is unchanged.

**Acceptance Scenarios**:

1. **Given** a running task without dispatch intent, **When** the restart rule is applied, **Then** the task becomes interrupted, with actor system and a restart reason.
2. **Given** a running task whose dispatch may have been sent, **When** the restart rule is applied, **Then** it becomes uncertain.
3. **Given** a ready or waiting-approval task, **When** the restart rule is applied, **Then** it is unchanged, and nothing is dispatched.

---

### User Story 4 - Attributable transition history (Priority: P2)

Each accepted move produces a transition record: task, from, to, actor (user, system or `agent:<role>`), reason, and a per-task sequence number that increases by one. The history can be replayed to the current state and checked for consistency.

**Why this priority**: The history provides provenance for audits and reconstruction, and it is what MG-359 persists.

**Independent Test**: Apply a sequence of moves, then validate the history. Valid histories replay to the final state. A history with a gap, a wrong `from`, an illegal pair or a non-permitted actor is rejected.

**Acceptance Scenarios**:

1. **Given** the moves queued→ready→running→waiting approval→succeeded, **When** the history is replayed, **Then** it ends in succeeded with sequences 1..4.
2. **Given** a history whose second record starts from a state other than the first record's `to`, **When** it is validated, **Then** it is rejected with `orch.task.history`.

### Edge Cases

- An unknown state name in stored data (for example a legacy `rejected`) is mapped explicitly or refused, never guessed.
- A reason longer than 2000 bytes, or one containing control characters other than tab, is refused (`orch.task.reason`).
- An agent role label that is not a valid role identifier is refused.
- A cancel request on an already-final task is refused, not silently accepted.
- Legacy `tasks.status` values that are not lifecycle states are mapped as follows: `waiting_review`→waiting approval, `approved`→succeeded, `rejected`→failed (reason "rejected"), `skipped`→cancelled (reason "skipped").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST define exactly nine task states with stable names: `queued`, `ready`, `running`, `waiting_approval`, `succeeded`, `failed`, `cancelled`, `interrupted`, `uncertain`.
- **FR-002**: The system MUST define one allowed-transition table (listed under Key Entities) and accept a move only if (from, to) is in it. Self-moves and moves out of `succeeded` or `cancelled` MUST be refused (`orch.task.transition`).
- **FR-003**: Each allowed transition MUST name the actors permitted to make it. User-only moves are: approve (waiting approval→succeeded), reject (waiting approval→failed), revise (waiting approval→queued), retry (failed→queued), resume (interrupted→queued), retry uncertain (uncertain→queued) and resolve uncertain as failed (uncertain→failed). Any other actor MUST be refused (`orch.task.actor`).
- **FR-004**: Cancel (any non-final state→cancelled) MUST be allowed for the user and the system (session cancellation), never for an agent.
- **FR-005**: The restart rule MUST map running→interrupted, or running→uncertain when dispatch may have been sent, and leave every other state unchanged. It MUST never produce a move that dispatches work.
- **FR-006**: Each accepted move MUST yield a transition record (task id, from, to, actor label, reason, per-task sequence starting at 1). Reasons MUST be at most 2000 bytes, with no control characters other than tab.
- **FR-007**: A history validator MUST replay records from `queued` and refuse gaps, mismatched `from`, illegal pairs and non-permitted actors (`orch.task.history`).
- **FR-008**: The system MUST project each state onto the existing workspace `tasks.status` vocabulary (MG-319) and map that vocabulary back. The projection is: queued→queued, ready→queued, running→running, waiting_approval→waiting_review, succeeded→approved, failed→failed, cancelled→cancelled, interrupted→interrupted, uncertain→uncertain. The reverse mapping includes `rejected`→failed and `skipped`→cancelled.
- **FR-009**: The full transition table MUST be exportable as deterministic data (JSON), so documentation and tests compare against one source.
- **FR-010**: The model MUST be pure and deterministic, with no clock, network, storage or UI dependency. Persistence is MG-359.

### Key Entities

- **TaskState**: one of the nine states. Final states are succeeded and cancelled. The active state is running. The attention states are waiting approval, failed, interrupted and uncertain.
- **Allowed transition table** (from → to: permitted actors):
  - queued → ready: system. queued → cancelled: user, system.
  - ready → running: system, agent. ready → queued (prerequisite reopened or reassigned): user, system. ready → cancelled: user, system.
  - running → waiting_approval, succeeded, failed: system, agent. running → interrupted, uncertain: system. running → cancelled: user, system.
  - waiting_approval → succeeded, failed, queued: user. waiting_approval → cancelled: user, system.
  - failed → queued: user. failed → cancelled: user, system.
  - interrupted → queued: user. interrupted → cancelled: user, system.
  - uncertain → queued, failed: user. uncertain → waiting_approval (reconciled: a committed candidate was found): system. uncertain → cancelled: user, system.
- **TransitionRecord**: task id, sequence, from, to, actor, reason.
- **Actor**: user, system, or agent with a role id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 81 (from, to) pairs are tested. Exactly the 23 listed pairs are accepted for at least one actor, and the other 58 are refused.
- **SC-002**: Each of the 7 user-only moves is refused for the system and for an agent in 100% of tests.
- **SC-003**: The restart rule changes only the running state, in 18 of 18 tested combinations (9 states × dispatch intent yes/no).
- **SC-004**: Each of the 9 states round-trips through the workspace status projection to a documented state, and each of the 10 legacy statuses maps to a lifecycle state.
- **SC-005**: The lifecycle builds and its tests pass in the Qt-free core build.

## Assumptions

- Defaults recorded for clarify: final states are only succeeded and cancelled. Failed stays retryable by the user. Rejection by the user maps to failed with reason "rejected", and there is no separate rejected state, because the nine-state list is fixed by the plan.
- `ready` is a stored state set by the system when prerequisites are satisfied (MG-358 computes that). It is not derived on every read.
- Persisting states and records, and the session-level Resume action, belong to MG-359. Assignment changes belong to MG-360. The GUI progress map comes later.
- Agents are role tasks acting through the coordinator. They may start work and report outcomes, but they never approve, retry or resume.
