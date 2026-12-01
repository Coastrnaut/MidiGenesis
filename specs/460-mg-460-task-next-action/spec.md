# Feature Specification: MG-460 Task next action

**Feature Branch**: `worktree-agent-a7f7444ad5f4fe8bf` (spec directory `460-mg-460-task-next-action`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-460 Task next action: Show next unfinished task and reason blocked. Define prioritized
user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Derived
from DAG; no invented ETA/progress. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 4 ("Show actual task counts and statuses, not invented progress/ETA"), section 6
("Durable task DAG ... Progress is actual task states (queued/running/waiting review/approved/failed/interrupted/
uncertain)"). Builds on the MG-358 task graph and readiness rule, MG-357 task states, MG-367/368 plan and milestone
decisions, MG-341 pending request decisions and the MG-459 run controls.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which order decides among several ready tasks? → A: The MG-358 topological order (earliest added first among
  available tasks), restricted in collaborative sessions to tasks of an open milestone.
- Q: Is a task in the "ready" state (dispatcher picked it) shown as next even when its readiness was not recomputed? →
  A: Yes, after the queued-and-ready computation finds none: an already ready task is the next one to start.
- Q: Which pending requests count? → A: Only unresolved requests (MG-341: never sent, unknown, response incomplete)
  whose task belongs to this session.
- Q: Is the next action stored? → A: No. It is computed on demand from records and never written, so it cannot drift
  from the durable state.
- Q: What counts as "done"? → A: Final tasks (succeeded and cancelled); failed, interrupted and uncertain tasks are
  unfinished.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what happens next (Priority: P1)

The musician sees one plain sentence saying what happens next in the session: either a step that is theirs (approve the
plan, define milestones, start the run, review a proposal, decide an open request that may already have been charged,
retry a failed task, approve a milestone, resume after reopening), marked "Your step", or the next task the run may
start (its prerequisites are all done), or that tasks are running. When everything is finished it says so.

**Why this priority**: The scope ("show next unfinished task").

**Independent Test**: Walk a session through its states and compare the next action at each step with the expected
step; the "next task" equals the first ready task of the dependency graph (oracle: the MG-358 readiness rule over the
stored states).

**Acceptance Scenarios**:

1. **Given** an unapproved guided plan, **When** the next action is shown, **Then** it is "Your step: approve the plan".
2. **Given** an approved plan and a started run, **When** shown, **Then** it names the first task whose prerequisites
   are all done, in dependency order.
3. **Given** a task waiting for approval, **When** shown, **Then** it is "Your step: review the proposal of <task>".
4. **Given** a request with an unknown outcome, **When** shown, **Then** deciding it comes first and the text says it
   may already have been charged.
5. **Given** a reopened session, **When** shown, **Then** it is "Your step: resume the session".

---

### User Story 2 - Know why other tasks wait (Priority: P1)

Below the next action, every unfinished task that cannot start yet is listed with the exact tasks it waits for and
their current states (for example "bass@s02: waits for harmony@song (running)").

**Why this priority**: The scope ("reason blocked").

**Independent Test**: The listed waiting tasks and their reasons equal the MG-358 readiness report of the stored
states, task for task.

**Acceptance Scenarios**:

1. **Given** queued tasks with unfinished prerequisites, **When** shown, **Then** each is listed with every unfinished
   prerequisite and its state.
2. **Given** a prerequisite that becomes done, **When** shown again, **Then** the waiting list no longer names it.

---

### User Story 3 - Honest counts (Priority: P2)

The card shows "N of M tasks done; K unfinished" and nothing else about progress: no percentage, no bar, no estimated time.

### Edge Cases

- Closed (cancelled or completed) session: "nothing runs".
- Collaborative session: the next task is only one inside an open milestone; a milestone whose tasks are finished asks
  for its approval.
- Ready tasks while the run is paused or not started: says the run is not running.
- Reading the next action never writes, sends or starts anything.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The next action MUST be derived only from durable records (task graph, task states, session status and
  run controls, plan and milestone decisions, pending request decisions).
- **FR-002**: The next action MUST be one of a fixed set of kinds, each with one plain sentence, and MUST say whether
  the step is the person's.
- **FR-003**: The precedence MUST be: closed; open request decisions; resume; done; plan approval; milestones; start;
  reviews; uncertain tasks; failed tasks; milestone approval; next ready task (inside an open milestone); a task already
  in the ready state; running tasks; interrupted tasks (resume); blocked.
- **FR-004**: The next task MUST be the first ready task in dependency order (MG-358 readiness: all prerequisites
  succeeded).
- **FR-005**: Every queued task with unfinished prerequisites MUST be listed with each unfinished prerequisite and its
  state.
- **FR-006**: Counts MUST be actual (done, unfinished, total); no percentage, bar or time estimate anywhere.
- **FR-007**: Reading the next action MUST NOT write, send or start anything.
- **FR-008**: The card MUST label a person's step in text and be readable by assistive technology.

### Key Entities

- **Next action**: kind, person's step yes/no, task (plan key) when relevant, sentence, waiting tasks, counts.
- **Waiting task**: key, role, state, unfinished prerequisites with their states, reason sentence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the step-by-step scenarios, the next action matches the expected kind at every step.
- **SC-002**: The waiting list equals the readiness oracle exactly (same tasks, same prerequisites).
- **SC-003**: No displayed text contains a percentage sign or a time estimate.
- **SC-004**: The number of stored records is identical before and after reading the next action.

## Assumptions

- "Done" counts final tasks (succeeded and cancelled); failed tasks are unfinished.
- The card is a standalone widget; shell placement belongs to MG-466.

## Non-goals

- Executing the next action (each belongs to its own control).
- Estimates of time or effort.
