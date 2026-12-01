# Feature Specification: MG-476 Stage history

**Feature Branch**: `476-mg-476-stage-history`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-476 Stage history: Timeline of completed stages, checkpoint and decision timestamps. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Reopen shows same records; no recomputed imaginary history. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-475. A durable song session (MG-359) records append-only events for its
creation, every stage change (plan, foundation, sections, arrangement, review, approval, done), mode and status changes,
and the person's decisions (MG-367..369 mode decisions); checkpoints of the session's branch are recorded with their
reason and time (MG-342/343); task transitions are recorded per task (MG-357). This feature adds a read-only timeline
of a session: which stages were completed and when, when checkpoints were taken, and when each decision was made -
exactly as recorded. Nothing is interpolated, estimated or recomputed; a stage without a recorded completion shows none.
Reopening the workspace shows the same timeline.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: What makes a stage "completed"? → A: Only a recorded stage change (session.stage event) whose "from" is that stage, at that event's time and actor; the final "done" stage counts as completed when the session's status changed to completed. Task states never complete a stage.
- Q: What about stages passed over by a jump? → A: Stages strictly between "from" and "to" of one recorded change are "skipped" with that event's time; a stage the session never reached is "not reached". A stage can be re-entered (the person moves back): each recorded interval is listed; the stage row shows the latest.
- Q: Which events belong on the timeline? → A: Every event whose subject is the session (session.created, session.stage, session.mode, session.status, mode.decision, pause/resume/cancel records and any other session-subject record, shown by its kind) plus checkpoint.created events whose branch is the session's branch and whose time is not before the session's creation. Unknown session-subject kinds are listed by kind (never dropped, never interpreted).
- Q: How are equal times ordered and what does reopening guarantee? → A: Stored order (the store's event order for the session subject, checkpoints merged by time with stored order as tie-break). Rebuilding from the same records yields byte-identical text; the test compares text before and after reopening the workspace service.
- Q: How are times shown? → A: The recorded UTC time formatted with the workspace's UTC formatter; no relative times ("2 minutes ago") and no durations except differences of two recorded times.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how the session progressed (Priority: P1)

The musician opens the stage history and sees each stage in order with when it started and when it was completed (the
recorded stage change that moved past it), who moved it, and the current stage marked as current, not completed.

**Why this priority**: Core scope - timeline of completed stages.

**Independent Test**: For a fixture session moved plan -> foundation -> sections, the timeline lists plan and foundation
as completed at the recorded times and actors, sections as current with no completion, the later stages as not reached.

### User Story 2 - Checkpoints and decisions on the same timeline (Priority: P1)

Checkpoints taken on the session's branch (timer, stage, close, manual) and every decision of the person (plan, patch,
milestone, promotion; approve, reject, revise) appear at their recorded times, together with mode and status changes
(pause, resume, cancel), in time order.

**Why this priority**: Core scope - checkpoint and decision timestamps.

**Independent Test**: The timeline entries equal the stored events (kind, time, actor, detail) in event order; a
checkpoint on another branch is not listed.

### User Story 3 - The same history after reopening, never an invented one (Priority: P1)

After closing and reopening the workspace the timeline is identical. Entries come only from stored records: no
estimated times, no stage completions inferred from task states, no gaps filled in.

**Why this priority**: Acceptance - reopen shows same records; no recomputed imaginary history.

**Independent Test**: The timeline text built on a reopened service equals the text before; a session whose stage was
never changed shows only "plan (current, started at session creation)"; tasks that succeeded do not create stage
completions.

### Edge Cases

- A stage skipped by the person (moved more than one step): the skipped stages show "skipped" (recorded jump from -> to), not completion times.
- A malformed event: reported as a note; the rest of the timeline is shown.
- Events with equal times: kept in their stored order.
- Read-only workspace: the timeline works.
- Unknown session: error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The history MUST list the seven stages in order, each with status completed / current / skipped / not reached, its start time (session creation for plan, otherwise the recorded change into it) and completion time (the recorded change out of it), with the actor of each change.
- **FR-002**: The timeline MUST list, in stored order, every session event: creation, stage change, mode change, status change (pause, resume, cancel, complete, interrupted), each decision of the person (subject, choice, rationale, task or candidate where recorded), and every checkpoint of the session's branch (reason, version) from the session's creation on.
- **FR-003**: Every entry MUST carry the recorded time and actor; nothing may be derived from task states, wall clock or estimates.
- **FR-004**: Building the history MUST be deterministic: the same records give the same text, also after reopening.
- **FR-005**: Malformed events MUST be reported as notes without stopping the history.
- **FR-006**: A panel MUST show the stages table and the timeline table with times as text (UTC), keyboard reachable with spoken names and status words (not colour alone), plus the full history as text.
- **FR-007**: The history MUST show only structured record fields (actor, mode, stage and status changes with their recorded reason, decisions with the person's recorded rationale, checkpoint reason and version); it MUST NOT show brief, prompt or transcript text. (Lead review 2026-12-01, closes checklist CHK017; matches src/orchestration/stage_history.cpp.)

### Non-functional Requirements

- **NFR-001**: Building the history stores nothing and contacts no provider; the core part has no Qt and no network.
- **NFR-002**: A session with 1000 timeline entries builds its history in under 1 second on the reference host (Release).

### Non-goals

- Task-level progress (MG-469 progress map, MG-470 timeline task events), filtering (MG-477), editing history.

### Key Entities

- **Stage row**: stage, status, started (time, actor), completed (time, actor).
- **Timeline entry**: time, kind (created, stage, mode, status, decision, checkpoint), actor, detail, source event.
- **Stage history**: session, branch, stages, entries, notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of timeline entries equal the stored events (time, kind, actor, detail) for the fixture.
- **SC-002**: The history text after reopening equals the text before (byte for byte).
- **SC-003**: 0 entries or completion times without a stored record.

## Assumptions

- Times are shown as recorded (UTC milliseconds rendered as ISO-8601 UTC text).
- Checkpoints belong to the session when they are on the session's branch and not older than the session's creation.
- The panel is standalone; the Studio 2.0 History workspace hosts it later.
