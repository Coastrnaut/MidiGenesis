# Feature Specification: MG-497 Candidate browser

**Feature Branch**: `497-mg-497-candidate-browser`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-497 Candidate browser: Show persisted candidates by task, branch, section, provider and status. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Reopen returns exact candidates; filters accurate. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-496 (sequencing predecessor). Stored candidates (MG-363) already
persist every validated musical result with its task, role, provider profile, model label, mock flag, base version,
candidate version and change counts; durable song sessions (MG-359) own the tasks and their musical regions; the mode
decisions (MG-367..369) record the person's approve, reject and revise choices; the approval inbox (MG-454) lists only
undecided candidates of open sessions. What is missing is one place that lists every stored candidate of the song,
decided or not, from any session, and narrows the list by task, branch, section, provider and status. The browser is a
read model: it owns no data, writes nothing and never contacts a provider. Candidates, sessions and decisions stay owned
by their existing stores.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: When a candidate has a recorded decision and its base also moved, which status wins? → A: The decision wins (approved, rejected or revision requested); "stale" applies only to undecided candidates, and the row text still says when the base moved.
- Q: How is a task's section named when its bars do not match one section exactly? → A: Section label when the task region equals one section's bars of the candidate's base song; "whole song" for song-wide tasks; otherwise "bars a-b". The section filter matches that exact label.
- Q: Are candidates outside any session listed? → A: Yes, from the candidate events, with session "none", branch "none" and section "unknown section"; they can be filtered like the others.
- Q: What does the browser do when a candidate record or event is damaged? → A: It fails with the store's integrity error (cand.record / cand.integrity) and shows that error; it never shows a partial list as complete. An unreadable session only adds a note.
- Q: How is "filters accurate" demonstrated? → A: The test compares, for every filter value offered and for combined filters, the browser's filtered rows with an independent filter written in the test over the full list, and checks reopen equality field by field.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every stored candidate (Priority: P1)

The musician opens the candidate browser and sees every candidate the song holds: for each, the task and its plan key,
the session branch it was prepared for, the section or bars it covers, the role, the provider profile and model label
(or "scripted test result (mock)"), its status (undecided, approved, rejected, revision requested, stale) and its change
counts. Candidates of finished and cancelled sessions are listed too.

**Why this priority**: Without the full list nothing can be compared or auditioned (MG-498..511).

**Independent Test**: Store candidates for several tasks of two sessions, decide some, then list: every stored
candidate appears exactly once with the recorded fields.

**Acceptance Scenarios**:

1. **Given** three candidates of two tasks in a guided session and one candidate in a collaborative session, **When**
   the browser lists them, **Then** four rows appear in a stable order with task key, branch, section, role, profile,
   model, mock flag and counts equal to the stored records.
2. **Given** a candidate the person approved and one they rejected, **When** listed, **Then** their statuses are
   "approved" and "rejected"; an undecided candidate whose base is no longer the head of its branch is "stale".

---

### User Story 2 - Narrow the list (Priority: P1)

The musician filters by task, branch, section, provider profile and status, alone or combined; the list shows exactly
the candidates matching every chosen filter, and the available filter values come from the stored candidates.

**Why this priority**: Acceptance - "filters accurate".

**Independent Test**: For every single filter value and for combined filters, compare the shown rows with an
independent filter of the full list computed by the test.

**Acceptance Scenarios**:

1. **Given** the four candidates above, **When** filtering by section "intro", **Then** only candidates of tasks
   covering the intro are shown.
2. **Given** filters for branch and status together, **When** applied, **Then** the result is the intersection.
3. **Given** a filter value that matches nothing, **When** applied, **Then** the list is empty and says so; nothing is
   written.

---

### User Story 3 - Reopen returns the same candidates (Priority: P1)

After closing and reopening the song, the browser shows exactly the same rows in the same order with the same fields.

**Why this priority**: Acceptance - "Reopen returns exact candidates".

**Independent Test**: List, reopen the workspace from the same store, list again: the two lists are equal field by
field.

---

### User Story 4 - Keyboard and screen reader (Priority: P2)

Every row has a full text description (no colour or icon needed to read status), the filters are reachable with Tab
and the list with the arrow keys; choosing a row offers the proposal detail of that candidate (MG-455).

### Edge Cases

- A session that cannot be read: its candidates are still listed from the candidate records (no session branch or
  section), and a note names the session.
- A candidate whose task belongs to no session (free-standing result): listed with session "none", section from its
  stored task region unavailable ("unknown section").
- A damaged candidate record or event: the browser fails with the store's integrity error (cand.record / cand.integrity)
  rather than show a partial, silently wrong list.
- Lineage children (MG-456) and variants (MG-457) are ordinary candidates of their task and appear as such.
- An empty song: "No candidates are stored for this song."

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The browser MUST list every stored candidate of the workspace exactly once, read from the durable
  candidate records, including candidates of sessions in any status.
- **FR-002**: Each row MUST show the candidate record id, task id and plan key, session and its branch name, the
  candidate's own draft branch, section label or bar range (or "whole song"), role, provider profile, model label, mock
  flag, change counts (added, removed, modified), creation time and status.
- **FR-003**: Status MUST be derived from durable decisions only: the newest patch decision on that candidate gives
  approved, rejected or revision requested (a decision wins over a moved base); otherwise "stale" when the candidate's
  base is not the head of its session branch, else "undecided".
- **FR-004**: Filters MUST exist for task, branch (session branch name), section (label, "whole song" or bar range),
  provider profile and status; combined filters MUST intersect; an unset filter matches everything.
- **FR-005**: The selectable filter values MUST be exactly the distinct values present in the unfiltered list, sorted.
- **FR-006**: Row order MUST be deterministic: session creation time, then task queue order, then candidate creation
  time, then storage order.
- **FR-007**: Listing and filtering MUST NOT write to the workspace (no event, blob, revision, branch or attempt) and
  MUST NOT contact any provider.
- **FR-008**: Reopening the workspace MUST reproduce an identical list (same rows, order and fields).
- **FR-009**: Each row MUST have a complete textual description stating status in words.
- **FR-010**: The panel MUST be operable by keyboard with accessible names on every control.

### Non-functional Requirements

- **NFR-001**: The core read model has no Qt or network dependency.
- **NFR-002**: Listing 500 stored candidates completes within 2 seconds on the build host (measured, reported).

### Key Entities

- **Candidate row**: read-only projection of one stored candidate plus its task, session and decision status.
- **Candidate filter**: optional task, branch, section, provider and status values.

### Non-goals

- Deciding, deleting or editing candidates (approval inbox MG-454 and proposal detail MG-455 remain the paths).
- Comparison, diff and audition (MG-498..501).

## Success Criteria *(mandatory)*

- **SC-001**: 100% of stored candidates in the fixture appear exactly once with fields equal to their records.
- **SC-002**: For every filter value and the tested combinations, shown rows equal an independent filter of the full
  list (0 mismatches).
- **SC-003**: A reopened workspace yields an identical list.
- **SC-004**: Listing writes 0 events and creates 0 provider attempts.

## Assumptions

- Candidates are enumerated from the append-only candidate events; a task's section comes from its durable session task
  region, labelled with the base song's section whose bars match exactly, else "bars a-b".
- "Provider" means the recorded provider profile ("offline" for native work); the mock flag is shown alongside.
- The panel is undocked like the other Round 3 review panels until the studio shell hosts it.
