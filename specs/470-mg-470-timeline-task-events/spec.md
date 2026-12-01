# Feature Specification: MG-470 Timeline task events

**Feature Branch**: `470-mg-470-timeline-task-events`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-470 Timeline task events: Overlay task activity and proposal markers on arrangement. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Click selects exact region and task details. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-469. The arrangement timeline (MG-432..436) is unchanged; a strip
under it shows, on the same bar axis, one bar per stored task of a durable session (its assignment region and state)
and one proposal marker per candidate stored for that task (MG-363). The region a click selects goes into the studio's
shared selection through the existing range selection (MG-435); details come from the MG-468 task card. Nothing is
written, started or sent.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): recommended options taken as documented reversible defaults, not owner
approvals. No owner blocker found.

- Q: Which bars does a whole-song task span on the strip? → A: Bar 1 to the arrangement timeline's last bar (its bar-rounded end of notes and sections); its selected region is the same span on every lane.
- Q: Where does a proposal marker sit when a task has several stored candidates? → A: Every marker sits at the start bar of the task region (candidates do not record their own bars); they overlap and the newest is drawn on top; each is listed in the details and reachable with the keyboard.
- Q: What does a click select when the task names no tracks? → A: All lanes of the song for the task's bars (the task's scope is "every track of the region").
- Q: Which session does the strip show? → A: The newest stored durable session unless the host sets one; the strip re-reads on song change and refresh.
- Q: What happens to the shared selection when a click cannot be resolved? → A: The shared selection is left unchanged and the strip's status names the reason (for example "orch.timeline.tracks").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where agents are working on the arrangement (Priority: P1)

Under the arrangement timeline the musician sees one lane per role. Each task is a bar spanning exactly the bars of
its region (whole-song tasks span the song), labelled with its key, state symbol and word; each stored candidate is a
proposal marker (diamond with a "P") at the start bar of its task region. The strip scrolls and zooms with the timeline.

**Why this priority**: Visibility of agent activity in musical context.

**Independent Test**: For a stored session, the number of bars equals the number of tasks, the number of markers the
number of stored candidates, and each drawn rectangle starts and ends at the pixel of its region's bars in the
timeline's viewport.

---

### User Story 2 - Click selects the exact region and shows the task (Priority: P1)

Clicking a task bar or a proposal marker (or pressing Enter on the focused one) selects exactly the task's bars and
tracks in the shared selection - the same range the timeline and roll show - and shows the task's details (assignment,
scope, provider and model, status, budget, last result; for a marker also the candidate version and branch).

**Why this priority**: The acceptance: click selects exact region and task details.

**Independent Test**: For every pixel of the strip the hit-tested event equals the event drawn there (markers on top
of bars); for every event the selected range equals the stored region's bars and the scope tracks' ids.

**Acceptance Scenarios**:

1. **Given** a bass task scoped to the Bass track on bars 5-8, **When** its bar is clicked, **Then** the shared selection holds bars 5-8 on the Bass track only, and the details name the task.
2. **Given** a stored candidate of that task, **When** its marker is clicked, **Then** the same region is selected and the details name the candidate version.
3. **Given** a task scoped to a track the song lacks, **When** clicked, **Then** nothing is selected and the reason is shown (never a wider region).

---

### User Story 3 - Keyboard (Priority: P2)

Left/Right move between events, Enter or Space selects; the focused event is outlined and its label is the strip's
accessible description.

### Edge Cases

- No workspace / no session: the strip is empty and says why.
- Session cannot be read: the error is named; no events.
- A region outside the song's range: the selection is refused with the range error, not clipped.
- The song changes: the strip re-reads; old selections are not reused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The strip MUST show one task event per stored task of the selected (default newest) session and one proposal marker per stored candidate, from stored records only.
- **FR-002**: Events MUST be placed in one lane per role (order of first task) and span exactly their region's bars on the arrangement timeline's axis (same viewport and header width).
- **FR-003**: Hit testing MUST use the drawn rectangles; proposal markers are on top of task bars; marker targets are at least 24 px wide.
- **FR-004**: Activating an event MUST set the shared selection to exactly the region's bars and scope tracks (all lanes when the scope names none) and show the task details; a scope with no track in the song MUST be refused with a reason.
- **FR-005**: Labels MUST carry the state symbol and word; markers a letter as well as colour; no percentages or estimates.
- **FR-006**: The strip MUST be keyboard operable (Left/Right/Enter/Space) with an accessible description of the focused event and all events.
- **FR-007**: Reading MUST NOT write, start or send anything; the strip re-reads on open, song change and refresh only.

### Key Entities

- **Task timeline event**: kind (task / proposal), task id and key, role, state, region bars (1-based inclusive), tracks, lane, candidate version/branch/record (markers).
- **Event rectangle**: event index, x, y, width, height (shared by drawing and hit testing).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of strip pixels hit-test to the event drawn there (every-pixel oracle).
- **SC-002**: 100% of activated events select exactly their stored region (bars and track ids).
- **SC-003**: Zero writes and zero network attempts while reading.
- **SC-004**: Every event is reachable and selectable with the keyboard.

## Assumptions

- Proposal markers are the stored candidates of the task (MG-363), which is what the person can approve.
- The strip is a separate widget placed under the timeline view by a host (not docked yet; seam for the shell owner).

## Non-goals

- Editing task regions by dragging; approving or rejecting from the strip (MG-454).
