# Feature Specification: MG-478 Task queue controls

**Feature Branch**: `478-mg-478-task-queue-controls`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-478 Task queue controls: Reorder independent pending tasks, retry, skip with explicit dependency rules. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Cannot skip hard prerequisites; changes durable. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-477. A durable song session (MG-359) keeps its planned tasks in a
queue order and a dependency graph (MG-358) in which every link is a hard prerequisite: a task becomes ready only when
all its prerequisites succeeded. The lifecycle (MG-357) already allows the person to retry a failed task, resume an
interrupted one, retry an uncertain one (a request may have been sent and charged) and cancel tasks. The musician
cannot yet change which independent pending task runs first, and has no single place for retry and skip with the
dependency consequences spelled out. This feature adds queue controls for one session: move a pending task earlier or
later past tasks it is independent of, retry (failed, interrupted, uncertain with an explicit acknowledgement), and skip
a task only when no unfinished task depends on it. Every change is the person's, is checked against the queue the
person saw, and is stored durably (queue positions and an event, or a lifecycle transition). The session service
remains the owner of tasks; nothing here sends a request or starts a task.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which prerequisites are "hard"? → A: Every MG-358 dependency link; readiness needs every prerequisite succeeded, so a skipped (cancelled) prerequisite would block its dependents forever. Skip is therefore refused while any dependent is unfinished.
- Q: Can the person skip a task together with all its dependents in one action? → A: No (not in this feature); the preview names the dependents and the person skips them first, leaves before roots, so nothing is cancelled without being named.
- Q: What is the queue version a change must match? → A: A SHA-256 over every task's id, queue position, state and transition count, in queue order; the panel holds the version it displayed.
- Q: How is a reorder stored? → A: The two swapped tasks' queue positions are rewritten in their task plan records and one `task.queue_move` event (subject = session id) records actor, task, swapped task and both positions, in one transaction.
- Q: What does retry of an uncertain task require? → A: An explicit acknowledgement flag from the person ("may send and charge the request again"); without it the control refuses (orch.queue.ack).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Do the chorus first (Priority: P1)

The foundation is done. The musician wants the chorus bass before the verse bass. They select "bass@s03" and move it
earlier past "bass@s02" and "bass@s01" (independent tasks). The new order is stored; after reopening it is the same and
the next ready task is the chorus bass.

**Why this priority**: Core scope - reorder independent pending tasks; changes durable.

**Independent Test**: Move a pending task earlier twice; the stored queue order, the readiness order and a reopened
session all show the new order; a queue-move event names the person, the task and the positions.

**Acceptance Scenarios**:

1. **Given** bass@s03 and bass@s02 are pending and independent, **When** the person moves bass@s03 earlier, **Then** they swap positions durably.
2. **Given** expression@s01 depends on orchestration@s01, **When** the person tries to move expression@s01 before it, **Then** the move is refused naming the prerequisite and nothing changes.
3. **Given** a running or finished task, **When** the person tries to move it, **Then** it is refused (only pending tasks move).

---

### User Story 2 - Skip without breaking the plan (Priority: P1)

The musician decides the intro needs no expression pass. Skipping "expression@s01" is allowed because nothing waits
for it except the review, so the controls explain that the review depends on it. Skipping "harmony@song" is refused:
it is a hard prerequisite of bass, rhythm and other unfinished tasks, which are listed.

**Why this priority**: Acceptance - cannot skip hard prerequisites.

**Independent Test**: For every task of the default plan, the skip preview lists exactly the unfinished tasks that
depend on it directly or indirectly (oracle from the graph); skip succeeds only when that list is empty; a skipped task
is cancelled with a recorded "skipped" reason.

**Acceptance Scenarios**:

1. **Given** unfinished dependents exist, **When** the person skips the task, **Then** it is refused with the dependents named and nothing is stored.
2. **Given** every dependent is finished or cancelled, **When** the person skips, **Then** the task is cancelled durably with the reason "skipped by the person: <reason>".

---

### User Story 3 - Retry deliberately (Priority: P1)

A task failed; the musician retries it and it is queued again. An interrupted task is resumed the same way. A task with
an uncertain outcome (a request may already have been sent and charged) can be retried only after the musician ticks
"I understand this may send and charge the request again".

**Why this priority**: Scope - retry with explicit rules; uncertain requests are never retried silently.

**Independent Test**: failed and interrupted tasks become queued with a person transition; an uncertain task is
refused without the acknowledgement and queued with it; other states are refused.

**Acceptance Scenarios**:

1. **Given** a failed task, **When** retried, **Then** it is queued with a recorded person transition.
2. **Given** an uncertain task, **When** retried without acknowledgement, **Then** it is refused and nothing changes.

---

### User Story 4 - Keyboard, text and stale protection (Priority: P2)

The controls are reachable by keyboard with explicit shortcuts, every task row states its state and why a control is
unavailable in words, and a change made while the session moved on (another task started) is refused as stale.

### Edge Cases

- Moving the first pending task earlier or the last later: refused ("already first/last").
- Moving past a non-pending task: allowed when independent (positions of other tasks are otherwise unchanged).
- Session completed or cancelled: every control refused. Active, paused and interrupted sessions allow every control
  (the existing lifecycle service accepts the person's task moves while a session is paused or interrupted; it refuses
  only the system's and agents').
- Read-only workspace (second instance): the queue is shown, every change refused, nothing written.
- Agents and the system cannot use these controls.
- A damaged session cannot be read: the controls report it and change nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST show a session's tasks in queue order with state, region, role, prerequisites and, per
  task, whether move earlier, move later, retry and skip are available, with a reason in words when not.
- **FR-002**: Moving MUST apply only to pending tasks (queued or ready) and MUST swap the task with the nearest pending
  task in that direction, refusing when the task would pass any task it depends on or that depends on it (directly or
  indirectly), so the queue always stays in dependency order.
- **FR-003**: A move MUST be stored in one transaction: the new queue positions of the moved tasks and a queue-move
  event (person, task, from, to, swapped task); reopening MUST show the stored order and readiness MUST follow it.
- **FR-004**: Skip MUST be allowed only for queued, ready, failed or interrupted tasks with no unfinished dependents
  (direct or indirect; unfinished = not succeeded and not cancelled); otherwise refused naming every unfinished
  dependent. A skip MUST be stored as the person's cancel transition with reason "skipped by the person" plus the
  optional text.
- **FR-005**: Retry MUST move failed -> queued (retry), interrupted -> queued (resume) and uncertain -> queued
  (retry_uncertain) only with the explicit charge acknowledgement; every other state MUST be refused.
- **FR-006**: Every change MUST be the person's (agents and the system refused), MUST be checked against the queue
  version the person saw (task order, states and transition counts; stale refused), and MUST be refused for completed
  or cancelled sessions and read-only workspaces with nothing stored.
- **FR-007**: No control MUST send a request, start a task, change an assignment, change the song or move a branch.
- **FR-008**: The panel MUST provide keyboard shortcuts for each control, a reason text per unavailable control, and
  state in words.

### Non-functional Requirements

- **NFR-001**: The queue logic MUST be part of the Qt-free core (no Qt, no network).
- **NFR-002**: Queue view of a 512-task session MUST be computed in under 200 ms (measured, reported).

### Non-goals

- Changing dependencies or adding/removing planned tasks (plan editing is MG-452).
- Reassigning providers (MG-479, MG-494) or soft/optional prerequisites (all MG-358 links are hard).

### Key Entities

- **Queue entry**: task, key, role, region, state, queue position, prerequisites, unfinished dependents, available controls with reasons.
- **Queue version**: fingerprint of order, states and transition counts that a change must match.
- **Queue-move event**: durable record of one reorder.

## Success Criteria *(mandatory)*

- **SC-001**: For every task of the default 3-section plan, the skip preview equals the graph oracle (0 differences) and skip succeeds exactly when it is empty.
- **SC-002**: 100% of stored moves survive reopening and keep the queue in dependency order; 0 moves that pass a dependency are accepted.
- **SC-003**: 0 retries of an uncertain task without acknowledgement; 0 changes accepted from agents, the system, stale versions, closed sessions or read-only workspaces.
- **SC-004**: 0 provider attempts and 0 song versions created by any control.

## Assumptions

- Every MG-358 dependency is a hard prerequisite (readiness requires a succeeded prerequisite); there are no soft links.
- Skipping is a cancel in the existing lifecycle (no new state), so a skipped task is final and visible in history.
- The panel is undocked until the shell hosts it.
