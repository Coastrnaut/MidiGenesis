# Feature Specification: MG-459 Session controls

**Feature Branch**: `worktree-agent-a7f7444ad5f4fe8bf` (spec directory `459-mg-459-session-controls`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-459 Session controls: Start, pause, cancel, resume and save/close with truthful task
status. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data
ownership and acceptance: No background provider call on reopening; explicit resume. Preserve existing functionality and
approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Resume from committed boundary, no automatic network on reopen. Cancel stops
new dispatch and preserves prior completed results"), section 6 ("On project reopen, show pending tasks ... and user
Resume action; do not send automatically"; "User can pause/cancel"; "Progress is actual task states") and section 4
("Show actual task counts and statuses, not invented progress/ETA"). Builds on the MG-359 session service, MG-357 task
states and restart rule, MG-367/368 plan and milestone decisions, MG-369 autonomous start, MG-370 pause/resume, MG-371
cancellation, MG-341 pending request decisions and the MG-458 policy (limits for the autonomous start).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker. No provider exists in this feature's tests; "nothing sent" is shown by an unchanged request journal and ledger.

- Q: How does the application know after reopening that the run must not continue by itself? → A: Opening records a
  reopen marker on the session; the run counts as running only when a start or resume record is newer than the latest
  reopen marker. So even a session with no running task needs the person's Resume after reopening.
- Q: What does Save & close do with an active run? → A: It requests a pause (MG-370) so nothing new starts, saves a close
  checkpoint of the session branch and records the open work; it does not cancel or complete anything.
- Q: Is Resume after reopening the same as Resume after a pause? → A: Yes for the person; for a paused or interrupted
  session it runs the MG-370 resume (interrupted tasks queued again), and in every case it records a resume record that
  re-opens the gate.
- Q: Which state counts as "started" for Pause availability? → A: A run start newer than the latest reopen, with the
  session active and no pause pending.
- Q: What is shown when a request outcome is unknown? → A: The count of the session's pending request decisions with
  the note that an earlier request may already have been charged; the decision itself stays with MG-494.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Start, pause, resume and cancel a run (Priority: P1)

The musician sees one set of controls for a song session - Start, Pause, Resume, Cancel and Save & close - and next to
them the actual state in words: whether the run is not started, running, pausing, paused, interrupted, cancelled or
completed, and how many tasks are in each state. Each control that cannot be used now is disabled and says why (for
example "approve the plan first"). Start begins the run only after the plan is approved (and, in collaborative mode, the
milestones are defined; in autonomous mode the explicit start records the limits of the current policy). Pause stops new
tasks from starting; running tasks finish their current step. Resume continues from the saved records. Cancel, after a
confirmation, stops the run and keeps finished results.

**Why this priority**: The scope of the feature.

**Independent Test**: Over a session: Start is refused before plan approval with its reason; after approval the run
starts; pausing with a running task shows "pausing"; resume returns to running; cancel closes the session and keeps
finished tasks.

**Acceptance Scenarios**:

1. **Given** an unapproved plan, **When** the musician looks at Start, **Then** it is disabled with "approve the plan
   first" and an attempt is refused without any change.
2. **Given** a started run with one running task, **When** the musician pauses, **Then** the state reads "pausing", no
   new task may start, and the running task is still counted as running.
3. **Given** a pause, **When** the musician resumes, **Then** the run continues and tasks may start again.
4. **Given** a cancel confirmation declined, **When** the dialog closes, **Then** nothing changes; accepted, **Then**
   the session is cancelled, finished results are kept and no further task may start.

---

### User Story 2 - Save, close and reopen without background work (Priority: P1)

The musician presses Save & close. New work is paused, a close checkpoint is saved, and the panel says which tasks were
still running and how many requests wait for a decision. When the project is opened again (or after a crash), the tasks
that were running are shown as interrupted - or uncertain when a provider request may already have been sent - and
nothing runs, nothing is sent and nothing is retried until the musician presses Resume.

**Why this priority**: The acceptance criterion "no background provider call on reopening; explicit resume".

**Independent Test**: Save & close with a running task whose request may have been sent; reopen in a new instance: the
task is uncertain, the request journal is unchanged, no task may start, Start is unavailable and Resume is available;
after Resume tasks may start and the uncertain task is left for the musician's decision.

**Acceptance Scenarios**:

1. **Given** a running task, **When** the musician saves and closes, **Then** a close checkpoint exists and the report
   names the running task.
2. **Given** the reopened project, **When** it loads, **Then** zero provider requests are recorded or sent and the
   restart rule has marked the running task interrupted or uncertain.
3. **Given** a started session with no running task that is reopened after a crash, **When** it loads, **Then** no
   task may start until the musician resumes.
4. **Given** the musician resumes, **When** the run continues, **Then** interrupted tasks are queued again, uncertain
   tasks and unknown requests stay for the musician's decision, and completed tasks are never run again.

---

### User Story 3 - Truthful status (Priority: P2)

The task counts are the actual numbers by state ("2 queued, 1 running, 1 waiting for your approval, 3 done"); there is no
percentage, progress bar or estimated time. Requests waiting for the musician's decision are counted and explained
(they may already have been charged).

### Edge Cases

- Agents and the system cannot use the controls (person only).
- Read-only project: state shown, every control disabled with "the project is open read-only".
- Start twice: refused ("already started; use Resume").
- Reopening twice: harmless and still sends nothing.
- Cancel of a cancelled session: unavailable with the reason.
- Autonomous start without a stored policy uses the derived policy (no provider requests allowed) and says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The controls Start, Pause, Resume, Cancel and Save & close MUST each report whether they are available now
  and, if not, why.
- **FR-002**: Start MUST require plan approval (guided, collaborative), defined milestones (collaborative) and MUST record
  a durable run start; autonomous Start MUST record the MG-369 start with the current policy's limits.
- **FR-003**: Pause and Resume MUST use the existing pause/resume rules (no new task starts while pausing or paused;
  completed tasks never rerun; uncertain tasks and unknown requests untouched).
- **FR-004**: Cancel MUST ask for confirmation in the panel and use the existing cancellation (finished results kept).
- **FR-005**: Save & close MUST stop new work (pause), save a close checkpoint of the session's branch and record which
  tasks were running and how many requests wait for a decision.
- **FR-006**: Reopening MUST only apply the restart rule (running tasks become interrupted, or uncertain when a request
  may have been sent) and MUST NOT send, queue, retry or start anything.
- **FR-007**: After reopening, no task may start until the person resumes, also when no task was running.
- **FR-008**: The state MUST show actual task counts per state and pending decisions, never a percentage or an estimate.
- **FR-009**: Only the person may use the controls; read-only projects refuse them.
- **FR-010**: A dispatcher-facing gate MUST tell whether a task may start now (run started, not pausing/paused,
  interrupted, cancelled or closed).
- **FR-011**: Every control MUST be keyboard reachable with accessible names and descriptions; reasons are text.

### Key Entities

- **Run start record**: session, reason (start or resume), mode, policy version (autonomous); the latest one newer than
  the latest reopen record means "running".
- **Reopen record**: session, number of tasks moved by the restart rule.
- **Close record**: session, close checkpoint, running tasks, pending decisions, counts per state.
- **Control availability**: control, available, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 provider requests are recorded or sent by reopening (request journal identical before and after, also
  when reopening twice).
- **SC-002**: 0 tasks may start after reopening until Resume; after Resume the gate admits tasks.
- **SC-003**: Every unavailable control carries a non-empty reason.
- **SC-004**: Task counts equal the stored task states exactly.

## Assumptions

- The run start is the person's go-ahead for the dispatcher; the controls themselves start no task and send nothing.
- The cancel confirmation defaults to "No".
- The bar is a standalone widget; shell placement belongs to MG-466.

## Non-goals

- Running tasks (dispatcher) and deciding unknown requests (MG-494 resume overview).
- Approving the plan or proposals (MG-451, MG-454).
