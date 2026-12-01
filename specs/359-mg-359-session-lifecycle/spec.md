# Feature Specification: MG-359 Session lifecycle

**Feature Branch**: `359-mg-359-session-lifecycle`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-359 Session lifecycle: Persist session config, current stage, task queue, mode and branch target. Acceptance: restart reconstructs the session without provider calls. Durable orchestration sessions in the workspace store (existing sessions, tasks, task dependencies, events and blobs records; no new migration), transitions persisted atomically, restart rule applied as recorded system transitions, never contacting a provider."

**Dependency**: MG-357 (lifecycle) and MG-358 (task DAG) are done on this branch. The workspace service, the MG-319 schema, the store port and the SQLite adapter (MG-322..324) are on main.

## Clarifications

### Session 2026-11-30

Each answer below is a reversible default I resolved and documented without input. None of them is an owner approval.

- Q: Is a new schema migration needed to store sessions? → A: No. The MG-319 sessions, tasks, task dependencies, events and blobs records already hold everything:
  - plan key, kind and region in the task scope (JSON)
  - configuration and stage in the session policy (JSON)
  - each transition as an append-only event, with the task as subject
  - the exact state, obtained by replaying those events; the coarse status column is the MG-357 projection, written in the same transaction

  This avoids a version gap in the migration list, because 0005..0009 are reserved for durability work.
- Q: How is a stale move detected? → A: The caller states the state it saw (the expected from-state) and the number of transitions it saw. Inside the write, both are compared with the stored values, and any difference is refused with `orch.session.stale`.
- Q: Does recovery run automatically when a session is loaded? → A: No. Loading is read-only. The caller runs recovery as an explicit system step on reopen. It records transitions only, and never dispatches.
- Q: Who may cancel a session? → A: The user or the system, for example when critical persistence fails. Cancel moves every non-final task to cancelled in the same write.
- Q: What is the queue? → A: The tasks' queue positions, which follow the topological order of the plan at creation. They are stable and do not change with state. MG-360 does not reorder them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Close the app, reopen, and the session is exactly where it was (Priority: P1)

A musician starts a song session in collaborative mode, targeting a draft branch, with a short brief. The session plans its tasks: form, harmony, motif, per-section bass, rhythm, orchestration and expression, then review. Some tasks finish and one is waiting for approval. When the app is closed and reopened, the session comes back with the same configuration, the same stage, the same task queue order, the same task states and the same dependencies. No request is sent to any provider (autocreator.md section 5: "Resume from committed boundary, no automatic network on reopen").

**Why this priority**: This is the feature's acceptance criterion and the core promise of durable orchestration.

**Independent Test**: Create a session on a persistent workspace and move tasks through several states. Close the store, reopen it, and reconstruct the session. Every persisted field is equal to its value before the restart. A counting mock provider, reachable from the test, records 0 calls.

**Acceptance Scenarios**:

1. **Given** a session with 16 planned tasks, 4 succeeded and 1 waiting approval, **When** the workspace is reopened and the session is loaded, **Then** the mode, branch target, stage, brief, configuration, queue order, every task state and every dependency are identical.
2. **Given** that reopen, **When** loading completes, **Then** no provider has been called and no task is running.

---

### User Story 2 - A crash never leaves work "running" (Priority: P1)

If the app stops while a task is running, the next load marks that task interrupted. If a provider request may already have been sent, because the task had a recorded dispatch intent, the task is marked uncertain instead. These marks are recorded as system transitions, with a restart reason, so the history stays complete. The session itself is marked interrupted. Work continues only when the musician presses Resume.

**Why this priority**: Honest recovery is required: no invented progress and no hidden duplicate charges.

**Independent Test**: Persist two running tasks, one with a dispatch intent and one without. "Crash" by dropping the session object without closing it, then reload. The first task is uncertain and the second is interrupted. Each has one new system transition. The session status is interrupted. Loading a second time changes nothing.

**Acceptance Scenarios**:

1. **Given** a running task with a dispatch intent, **When** the session is recovered, **Then** the task is uncertain, the reason names the restart, and only the user can retry it (MG-357).
2. **Given** a recovered interrupted session, **When** the system tries to resume it, **Then** it is refused. **When** the user resumes it, **Then** it becomes active, and its tasks stay as they are until the user acts.

---

### User Story 3 - Every change is durable and atomic (Priority: P2)

Each task move, stage change, mode change and status change (pause, resume, cancel, complete) is stored as one atomic write. That write includes the task's coarse workspace status and an append-only history event. A move prepared against an outdated state is refused, so two writers can never both win. If a write fails, nothing partial is visible.

**Why this priority**: The commit protocol requires atomic, single-writer persistence and refusal of stale updates.

**Independent Test**: Apply a move. Apply a second move whose expected previous state is outdated, and see it refused with `orch.session.stale`. Inject a store commit failure, and see that the state and history are unchanged.

**Acceptance Scenarios**:

1. **Given** a task waiting approval, **When** an agent tries to approve it, **Then** it is refused (MG-357) and nothing is stored.
2. **Given** a store whose next commit fails, **When** a transition is applied, **Then** the call fails and the reloaded session shows the previous state.
3. **Given** a cancelled session, **When** any task move other than cancel is applied, **Then** it is refused with `orch.session.closed`.

### Edge Cases

- A stored task whose history does not replay to its stored coarse status is reported as `orch.session.corrupt`. It is never silently repaired.
- An unknown session id gives `orch.session.not_found`. A store that is read-only refuses every write (`ws.store.read_only`). Recovery is then reported but not stored.
- The branch target must exist. A main-branch target is allowed only in guided mode, because autonomous and collaborative sessions work on drafts (autocreator.md section 6).
- The brief is at most 16 KiB of text and is stored content-addressed. A configuration that is too large is refused.
- A session with zero planned tasks is allowed (for example a review-only session).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST create a session from a configuration (mode, target branch, brief, policy settings, initial stage) and a planned task DAG (MG-358) in one atomic write. Every task MUST start queued, with its plan key, kind, region, role, queue position and dependencies.
- **FR-002**: Session state MUST be durable: configuration (policy JSON, at most 16 KiB), mode, target branch, current stage, status, brief (stored content-addressed), task queue order, task states, dependencies and every transition.
- **FR-003**: Each task transition MUST be validated by the MG-357 lifecycle. It MUST be checked against the expected current state (stale moves are refused), and it MUST be persisted atomically with the task's coarse workspace status and an append-only history event.
- **FR-004**: Stages MUST be: `plan`, `foundation`, `sections`, `arrangement`, `review`, `approval`, `done`. The system may advance the stage by exactly one step. The user may set any stage. Every change is recorded.
- **FR-005**: The session status MUST be one of active, paused, completed, cancelled or interrupted.
  - Pause and resume are user actions.
  - Cancel is a user or system action, and it cancels every non-final task.
  - Complete requires every task to be final.
  - Interrupted is set only by recovery, and only the user resumes from it.
- **FR-006**: The mode (guided, collaborative or autonomous) MUST be changeable only by the user, and every change is recorded.
- **FR-007**: The system MUST record a dispatch intent durably before work is handed to a provider, and the task MUST be running when it is recorded.
- **FR-008**: Loading MUST reconstruct the session from durable records only. It MUST rebuild the DAG, replay and check each task's history, and confirm that the coarse status matches. On any mismatch it MUST report `orch.session.corrupt`.
- **FR-009**: Recovery after restart MUST apply the MG-357 restart rule to every running task as a recorded system transition, using the dispatch intent to choose between interrupted and uncertain. If anything was running, it MUST set an active or paused session to interrupted. Recovery MUST be idempotent.
- **FR-010**: The session component MUST have no access to any provider, network or clock other than an injected time source. Loading and recovery MUST NOT start, queue or send any work.
- **FR-011**: The behavior MUST be identical on the in-memory reference store and the SQLite workspace store, including across a close and reopen of the SQLite file.
- **FR-012**: Session records MUST hold only ids, labels, bounded policy values, plan data and the user's brief. The service never writes provider credentials, API keys, account e-mail or personal file paths, and the brief is stored only locally, never sent by this feature.

### Key Entities

- **SessionConfig**: mode, target branch, brief text, policy (checkpoint seconds, default 10, range 1..3600; maximum revision rounds, default 2, range 0..10), initial stage.
- **OrchestrationSession**: session id, configuration, stage, status, brief hash, created and updated times, and the tasks in queue order.
- **SessionTask**: task id, plan key, kind, region, role, queue position, state, prerequisites, dispatch intent, and history (MG-357 transition records).
- **RecoveryReport**: the tasks that were moved (from running to interrupted or uncertain), and whether the session was marked interrupted.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a close and reopen of a persistent workspace, 100% of the session fields, the 16 task states, the queue order and every dependency are identical to their values before the restart. 0 provider calls are made.
- **SC-002**: In the crash test, 2 of 2 running tasks recover to the correct state (one uncertain, one interrupted). A second recovery changes 0 records.
- **SC-003**: A stale or illegal move, or a failed commit, leaves the stored session unchanged in every negative test.
- **SC-004**: The same scenario suite passes on both the in-memory and the SQLite store.

## Assumptions

- No new schema migration is needed. The sessions, tasks, task dependencies, events and blobs records from the MG-319 schema hold all of this state, as follows:
  - Plan key, kind and region go in the task scope.
  - The configuration and stage go in the session policy.
  - Transitions go in append-only events whose subject is the task.

  This avoids a migration-number gap with the durability work (0005..0009) and the provider tables (0002..0004).
- Each task's base revision is the target branch head when the session is created. Provider profile defaults to `offline`, and the seed comes from the session seed. MG-360 owns assignment changes.
- The GUI Resume action and the progress map come later. This feature provides the durable model and the recovery rule.
