# Feature Specification: MG-370 Pause and resume

**Feature Branch**: `370-mg-370-pause-and-resume`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-370 Pause and resume: Allow pause after the current atomic task, cancel pending jobs and resume from the last durable checkpoint. Acceptance: resume does not regenerate completed tasks or resend unknown requests. Builds on MG-359 pause/resume/recovery, MG-357 restart rule, MG-340/341 journal (never-sent intents, unknown outcomes), MG-367..369 gates."

**Dependency**: MG-369 (autonomous mode), and the session, lifecycle and request-journal features it builds on.

## Clarifications

### Session 2026-12-01

Each answer is a reversible default resolved without input (Round 3 agent rule); none is an owner approval.

- Q: What is the "atomic task" a pause waits for? → A: A running task's current step up to its next lifecycle move (submitted for review, completed, failed or cancelled). The MG-359 session status stays active while pausing so these system/agent moves remain possible; the status becomes paused when the last running task has moved.
- Q: Which requests are "pending jobs" to cancel? → A: Journal attempts of the session in state intent (recorded, never dispatched): they are abandoned through the MG-341 person's resolution (no charge is possible). Dispatched requests are in flight and are left to finish (the atomic step).
- Q: How is a pause recorded? → A: Events with subject = session: `session.pause_requested` (actor, reason, requeued tasks, abandoned attempts), `session.pause_settled` (checkpoint id) and `session.resumed`; the MG-359 `session.status` events record the status changes.
- Q: Does resume restart interrupted tasks by itself? → A: It moves interrupted tasks back to queued with the person's MG-357 `resume` move (the person pressed Resume). It never touches uncertain tasks or unresolved journal attempts; those wait for the person's MG-341 decision.
- Q: Which branch is checkpointed? → A: The session's target branch, with reason `stage` and no draft blob (MG-326 checkpoint as the person, who requested the pause).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pause lets running work finish, starts nothing new (Priority: P1)

While a session is working, the musician presses Pause. Tasks already running are allowed to finish their current atomic step (their result is received, validated and stored); nothing new starts. Pending jobs are cancelled: tasks that were ready to start go back to the queue, and requests that were recorded but never sent are abandoned (nothing was charged). When no task is running any more, the session becomes paused and a checkpoint of the session's branch is saved.

**Why this priority**: autocreator.md section 6: "User can pause/cancel and continue"; a pause must not lose or duplicate work.

**Independent Test**: With two running tasks, one ready task and one never-sent request, request a pause. The ready task is queued again, the never-sent request is abandoned, starting any task is refused, the two running tasks can still finish, and the session becomes paused (with a checkpoint) only after the second one finishes.

**Acceptance Scenarios**:

1. **Given** a pause request, **When** the system tries to start a task, **Then** it is refused.
2. **Given** a pause request with running tasks, **When** they finish, **Then** their results are kept and the session becomes paused with a checkpoint.
3. **Given** a pause request with no running task, **Then** the session is paused immediately.
4. **Given** an agent or the system, **When** it requests a pause, **Then** it is refused (only the person pauses).

---

### User Story 2 - Resume continues from the durable state, never redoing or resending (Priority: P1)

The musician resumes a paused (or, after a crash, interrupted) session. Before resuming, the musician can see a resume plan: the last checkpoint, the completed tasks that will be kept, the tasks that will run, the tasks waiting for approval, and the requests whose outcome is unknown. Resuming continues from the durable records: completed tasks are never run again, interrupted tasks go back to the queue, and requests whose outcome is unknown are never sent again automatically; they wait for the musician's explicit decision (MG-341).

**Why this priority**: the acceptance criterion.

**Independent Test**: Pause (or crash) a session with completed, interrupted and uncertain tasks and one unknown request. Resume. Completed tasks keep their exact history; interrupted tasks are queued; the uncertain task and its unknown request are untouched and still listed as needing a decision; the number of request-journal attempts is unchanged.

**Acceptance Scenarios**:

1. **Given** completed tasks, **When** the session is resumed, **Then** their history and results are unchanged and no new request is recorded for them.
2. **Given** a request with an unknown outcome, **When** the session is resumed, **Then** it is not resent and remains a pending decision.
3. **Given** an interrupted task, **When** the session is resumed, **Then** it is queued again by the person's resume.
4. **Given** a resumed session, **When** a dispatch is admitted for the uncertain task, **Then** it is refused until the person decides.

### Edge Cases

- A second pause request while one is pending is refused (`orch.pause.pending`); a resume clears a pending pause request without waiting.
- Pause applies in every mode (guided, collaborative, autonomous); mode gates remain in force after resume.
- A crash while a pause is pending: recovery (MG-359) marks running tasks interrupted or uncertain and the session interrupted; the pause request stays recorded; resume follows User Story 2.
- Tasks waiting for approval stay waiting; decisions are allowed while paused (MG-367).
- A read-only workspace refuses pause and resume.
- The resume plan is read-only and sends nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Only the person MAY request a pause or resume.
- **FR-002**: After a pause request, no task MAY become ready or running, and no new request MAY be admitted.
- **FR-003**: A pause request MUST cancel pending jobs: ready tasks return to the queue and recorded-but-never-sent requests of the session are abandoned as the person's choice.
- **FR-004**: Running tasks MUST be allowed to finish their current atomic step; the session MUST become paused, with a checkpoint of its branch, once no task is running.
- **FR-005**: The system MUST provide a read-only resume plan: last checkpoint, completed tasks, tasks to run, tasks waiting approval, interrupted and uncertain tasks, and pending request decisions.
- **FR-006**: Resume MUST NOT re-run completed tasks, MUST NOT send any request with an unknown or incomplete outcome, and MUST queue interrupted tasks again.
- **FR-007**: Pause requests, settled pauses and resumes MUST be recorded durably and survive reopen.
- **FR-008**: The pause/resume controls MUST send nothing themselves, have no Qt or network dependency and behave identically on the in-memory and SQLite stores.

### Key Entities

- **PauseRequest**: session, actor, reason, time; cancelled jobs (requeued tasks, abandoned requests).
- **PauseState**: running | pausing (n tasks still running) | paused.
- **ResumePlan**: last checkpoint, completed, to run, waiting approval, interrupted, uncertain, pending request decisions.
- **ResumeReport**: requeued tasks, kept tasks, untouched uncertain tasks and requests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 tasks start between a pause request and the resume.
- **SC-002**: After resume, 100% of completed tasks keep an identical history and 0 new requests are recorded for them.
- **SC-003**: 0 requests with an unknown outcome are sent by resume; 100% remain pending decisions.
- **SC-004**: Pause and resume records are identical after reopen.

## Assumptions

- The dispatcher that runs tasks calls the admission check before each request and the settle step after each task completes; this feature provides both.
- "Last durable checkpoint" is the MG-326 checkpoint of the session's branch written when the pause settles, plus the durable task and journal records (the state itself).
