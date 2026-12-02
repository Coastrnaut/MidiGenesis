# Feature Specification: MG-595 AI activity view

**Feature Branch**: `595-mg-595-ai-activity-view`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-595 AI activity view: One place showing what the AI is doing now: tasks, progress counts, cost and pending approvals, linked to details. Real durable state only; no invented progress; reachable from the Studio tab without menus."

**Dependency and data ownership**: Conservative predecessor MG-594 (contextual AI actions), built in the same worktree.
Built in parallel with MG-584 (information architecture), which decides the final home of the view; the view and its
status-bar button are installed by one call so they can be moved. Reads only: durable song sessions and tasks (MG-359),
the role visualization read models (MG-468 task cards, MG-469 progress map, MG-475 result summaries), the MG-463 cost
and token view over the MG-485 provider ledger, the MG-454 approval inbox and the MG-594 action records. It writes
nothing and contacts nothing.

## Clarifications

### Session 2026-12-02

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Which sessions count as "now"? → A: Active, paused and interrupted sessions with at least one task that is not finished; open sessions whose every task is succeeded or cancelled are counted in one line ("N other open sessions have every task finished") instead of listed (MG-594 creates one guided session per action, which would otherwise crowd the list).
- Q: Which tasks are "working now"? → A: Running, uncertain and interrupted tasks of open sessions; uncertain and interrupted tasks carry their state text (never resent; continues only when resumed).
- Q: Which cost is shown? → A: The newest budget period that has a stored budget or at least one attempt, through the MG-463 view (totals text says "lower bound" when a cost is unknown); the line always says costs are estimates from the person's prices and recorded usage.
- Q: How does the view stay current without inventing progress? → A: It re-reads durable records on open, on Refresh and on a 5-second read-only timer while the window is visible; between reads nothing is extrapolated.
- Q: How are details opened? → A: Each row carries a link (task, session, approval, cost, action); the studio host routes task and session to the Roles views on that session, approval and action to the AI composer's Approvals tab, cost to its Cost and tokens tab.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what the AI is doing now (Priority: P1)

While a song session runs, the musician glances at the status bar: "AI: 1 working, 2 to approve". Clicking it opens the
AI activity view: tasks working now (role, region, provider and model, mock labelled), each song session with counted
progress ("3 of 7 tasks finished"), approvals waiting, contextual actions needing attention and the recorded cost.

**Why this priority**: The person must know what runs, what waits for them and what it cost, without hunting through
panels.

**Independent Test**: Over a fixture with a running task, a task waiting approval with a candidate and a recorded
provider attempt, the view lists exactly those, with counts equal to the durable records.

**Acceptance Scenarios**:

1. **Given** a session with 7 tasks of which 3 succeeded, **When** the view is built, **Then** it shows "3 of 7 tasks finished" and no percentage or time estimate.
2. **Given** a task in the running state, **When** the view is built, **Then** it appears under "Working now" with role, region and provider text.
3. **Given** two candidates waiting approval, **When** the view is built, **Then** "Waiting for your approval" lists both, each with its inbox title.
4. **Given** nothing recorded, **When** the view is built, **Then** it says "No AI work is recorded for this song" and the button reads "AI: idle".

---

### User Story 2 - Cost from the recorded ledger (Priority: P1)

The view shows what the recorded provider attempts used and cost; estimates are labelled estimates and unknown costs
are named, never shown as zero.

**Independent Test**: With one attempt of known estimated cost and one with unknown cost, the cost line says the total
is a lower bound with one attempt of unknown cost, and says "estimate".

---

### User Story 3 - Jump to the details (Priority: P2)

Each row links to its details: a task or session opens the Roles views on that session, an approval opens the approval
inbox, cost opens the cost and token view, a contextual action opens the approvals (stored) or says what is uncertain.

**Independent Test**: Activating each row kind (Enter or double-click) emits a details request with the exact kind and
ids; the studio host routes it to the matching panel.

---

### User Story 4 - Reachable without menus (Priority: P2)

A permanent status-bar button opens the view in one step; the view is also a dock that the information architecture can
place on the Studio page. Both have accessible names and keyboard access.

### Edge Cases

- No song workspace (classic file or none): the button says "AI: no song workspace" and the view says why; nothing fails.
- A damaged session record: listed in notes with the reason; other sessions still show.
- A dispatch with no recorded outcome (uncertain) is shown as "uncertain: may have been sent; never resent automatically".
- Closed sessions (completed or cancelled) are not "now"; their tasks are not listed under Working now.
- Unknown token usage or cost stays "unknown"; budget absent says "no budget recorded".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build one activity summary from durable records only: open sessions (active, paused, interrupted) and their tasks, approval inbox items, provider ledger periods, and contextual action records.
- **FR-002**: "Working now" MUST list tasks that are running or uncertain (and interrupted, flagged), each with session, task key, role, region, provider text and model text (mock labelled).
- **FR-003**: Progress MUST be counts ("N of M tasks finished", plus running, waiting approval, failed, queued counts), never percentages or time estimates.
- **FR-004**: Pending approvals MUST be the MG-454 inbox items with their titles.
- **FR-005**: Cost MUST come from the MG-463 cost and token view of the recorded ledger; estimates MUST be labelled; unknown MUST be named and never counted as zero.
- **FR-006**: Contextual actions (MG-594) without a final outcome (interrupted, uncertain) MUST be listed with their state text.
- **FR-007**: Every row MUST carry a link (kind and ids) to its details; the host MUST route each kind to an existing detail view.
- **FR-008**: A permanent status-bar button MUST show a short count summary and open the view in one step; the view MUST also be available as a dock whose placement can be changed by one installer call.
- **FR-009**: Building the view MUST write nothing and send nothing; it MUST be safe on read-only projects.
- **FR-010**: Every control MUST have an accessible name; rows MUST read as text with no colour needed; the view MUST be keyboard operable (Tab to the list, Enter on a row).
- **FR-012**: Open sessions whose every task is finished MUST be counted in one line rather than listed as current work.
- **FR-011**: Unreadable records MUST be reported as notes, not hidden.

### Non-goals

- No controls that start, pause or approve work in this view (those stay in the existing panels it links to).
- No timing estimates, percent bars or invented progress.
- No final placement decision (MG-584/MG-596).

### Key Entities

- **Activity task**: session, task, key, role, state, region, provider/model text, link.
- **Activity session**: session, mode, status, brief label, counts per state, finished-of-total text.
- **Activity approval**: inbox item title and link.
- **Activity cost**: period label, attempts, requests, tokens, totals text (lower bound / estimate), open and uncertain attempts.
- **Activity action**: MG-594 action id, label, state text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The view opens from the main window in 1 step (status-bar button) with no menu involved.
- **SC-002**: 100% of counts shown equal the durable records in the test fixtures; 0 percent signs or estimate words in progress text.
- **SC-003**: Every row kind (task, session, approval, cost, action) has a working details link in tests.
- **SC-004**: Building the view writes 0 records (event count unchanged).

## Assumptions

- "Finished" counts succeeded and cancelled tasks; failed tasks are counted separately and are not finished.
- The cost line shows the newest budget period that has a stored budget or attempts; other periods stay in the MG-463 view.
- The button refreshes on a 5-second timer and whenever the studio stores something; the timer only reads.
- The Studio tab does not exist yet (MG-584); the status-bar button is the menu-free path until then.
