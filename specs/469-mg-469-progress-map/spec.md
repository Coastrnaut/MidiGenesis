# Feature Specification: MG-469 Progress map

**Feature Branch**: `469-mg-469-progress-map`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-469 Progress map: Track-by-section matrix with not started/queued/running/draft/approved/blocked. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Status derived from actual tasks and approvals; no fake percent. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-468. Rows are the song's tracks and columns its sections (main head
of the song workspace). Cell statuses come only from the stored tasks of one durable orchestration session (MG-359:
state and recorded moves with their actors; MG-360: the assignment scope - region and tracks; MG-358: prerequisites).
"Approved" means the person's recorded approve move. This feature only reads; it starts, approves or sends nothing.
The MG-444 overlay (composer-session proposals and candidate note counts) is unchanged and remains a separate view.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): recommended options taken as documented reversible defaults, not owner
approvals. No owner blocker found.

- Q: What counts as "approved" for a task? → A: Only a recorded move from waiting for approval to succeeded made by the person ("user"); a task the system or an agent completed directly is "draft" (a result exists that nobody approved).
- Q: Does a failure upstream block tasks further down the chain? → A: Yes. A queued or ready task is blocked when any direct or indirect prerequisite failed, was cancelled, was interrupted or is uncertain; the reason names the first such prerequisite found.
- Q: Which bars does a section column cover? → A: The section's bars as stored (start bar + 1 to start bar + length, 1-based inclusive like task regions); a task overlaps a column when any bar is shared.
- Q: When is the "outside sections" column shown? → A: Only when the song has no sections or a stored task region shares no bar with any section; whole-song tasks then cover it too.
- Q: Which session does the map show and does it keep the choice? → A: The newest durable session by default; the chosen session is kept across refreshes while it exists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which parts are done, in progress or stuck (Priority: P1)

The musician opens the progress map: one row per track, one column per section. Each cell shows one status - not
started, queued, running, draft, approved or blocked - by word, symbol and colour, with the exact number of tasks in
each status (for example "running (1 running, 2 draft, 1 approved)"). No percentage, bar or time estimate appears.

**Why this priority**: The acceptance: status derived from actual tasks and approvals, no fake percent.

**Independent Test**: For a stored session covering all six statuses, every cell equals an independent recomputation
from the stored task rows and moves; no cell text contains a percent sign or an estimate.

**Acceptance Scenarios**:

1. **Given** a running bass task on the verse scoped to the Bass track, **Then** the Bass x verse cell is "running".
2. **Given** a task the system completed without the person's approval, **Then** it counts as "draft", never "approved".
3. **Given** a task the person approved, **Then** it counts as "approved".
4. **Given** a failed rhythm task and the tasks waiting on it, **Then** those cells are "blocked" and the cause is named.
5. **Given** no task covers a cell, **Then** it is "not started".

---

### User Story 2 - Inspect a cell (Priority: P1)

Selecting a cell lists its tasks with key, role, task id, status and reason ("waiting for motif@song", "prerequisite
rhythm@s02 cancelled", "completed without an approval move").

**Independent Test**: The listed task ids equal the stored task ids that cover the cell.

---

### User Story 3 - Choose the session (Priority: P2)

The musician picks which stored session the map reflects (newest by default).

### Edge Cases

- No workspace: the grid shows the song's tracks and sections, all "not started", and says that progress is recorded only in a song workspace.
- No session: all "not started" with that note.
- A task naming a track the song lacks: an extra row named after it, marked "not in the song".
- A task region outside every section (or a song without sections): an "outside sections" column.
- Cancelled tasks do not count; their number is reported.
- Session cannot be read: the error is named; no statuses are guessed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Rows MUST be the song's tracks (plus rows for task track names the song lacks); columns MUST be the song's sections (plus "outside sections" when needed).
- **FR-002**: A task covers a cell when its assignment region overlaps the section's bars (whole song covers all) and its tracks include the row (empty tracks = every song track).
- **FR-003**: A task's status MUST be: running (running); draft (waiting for approval, or succeeded without the person's approve move); approved (succeeded through the person's approve move); blocked (failed, interrupted, uncertain, or queued/ready with any direct or indirect prerequisite failed, cancelled, interrupted or uncertain); queued (other queued/ready); cancelled tasks do not count.
- **FR-004**: A cell's status MUST be the first of blocked, running, draft, queued, approved present among its tasks, else not started, with exact counts per status.
- **FR-005**: No percentage, progress bar, estimate or invented value MUST appear.
- **FR-006**: Selecting a cell MUST list its tasks with key, role, task id, status and reason.
- **FR-007**: The session MUST be selectable; default newest.
- **FR-008**: Reading MUST NOT write, start or send anything.
- **FR-009**: The grid MUST be keyboard navigable (arrow keys between cells), each cell with an accessible text equal to its label, word + symbol + theme token colour.
- **FR-010**: The map MUST re-read on open, session change, song change and Refresh only.

### Key Entities

- **Progress cell**: status, counts per status, tasks (key, role, id, status, reason).
- **Progress map**: session, rows (track id, name, missing flag), columns (label, bars, outside flag), cells, task and cancelled counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of cells equal an independent oracle over the stored rows in the fixtures.
- **SC-002**: Zero texts contain a percent sign or an estimate.
- **SC-003**: Zero writes and zero network attempts while reading.
- **SC-004**: Every cell can be reached with the arrow keys and has an accessible text.

## Assumptions

- Precedence blocked > running > draft > queued > approved shows what needs attention first; counts show the rest.
- The panel is not docked (shell integration seam, as MG-444/467/468).

## Non-goals

- Percent complete, time estimates, starting or approving tasks from the map.
