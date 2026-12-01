# Feature Specification: MG-531 Accessible arrangement

**Feature Branch**: `531-mg-531-accessible-arrangement`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-531 Accessible arrangement: Provide keyboard navigation by track/section and textual task status. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Same actions as graphical timeline. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: The conservative predecessor MG-530 (piano-roll accessibility) is being built by another
agent at the same time in the piano-roll files; this feature touches only the arrangement timeline view, the Qt-free
timeline/arrange read models and the arrange panels, so the two do not overlap. It builds on the MG-433..MG-436
arrangement timeline, the MG-444 agent overlay, the MG-527 keyboard action map, MG-528 focus traversal and MG-529
spoken names. The song belongs to the song workspace; selection, focus and the status text are session view state;
nothing here writes the song.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker.

- Q: Should Left/Right also select the section's range, as a click does? → A: No. Left/Right only move the section focus (and announce it), so browsing never changes the selection; Enter or Space then selects the range. Parity is judged on the end state of the click versus Right+Enter.
- Q: Where does the keyboard bar cursor start when no bar was chosen before? → A: At the first bar of the focused section, else at the first bar visible in the view; it is clamped to [0, last bar of the song]. Ctrl+Left/Right then moves it by one bar and selects that one bar on the active lane's tracks (all selected tracks when several are selected and the active one is among them, as with a click).
- Q: Which key gives the full arrangement listing, and where does it appear? → A: Ctrl+L while the timeline has focus. The listing becomes the timeline's spoken description until the next navigation key, and the same text is available from the agent overlay panel's "Read arrangement" listing. Ctrl+L is not used by any window shortcut.
- Q: What is the keyboard equivalent of clicking the overview strip and of the wheel? → A: Home, End, PageUp and PageDown scroll (manual navigation, as the click and wheel are); +/- zoom around the playhead or centre; F fits the song and Shift+F fits the range or focused section. These already exist (MG-436); this feature records them in the parity table.
- Q: Where does the task status come from? → A: From the MG-444 agent overlay that the host supplies (the panel reads it from the song workspace). The timeline never builds one itself and never shows a status the overlay does not contain; without an overlay it says "AI work is shown for a song workspace only".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Everything the pointer does on the timeline, the keyboard does too (Priority: P1)

A musician who does not use a pointer reaches the arrangement timeline with Tab or F6 and does every timeline action
the pointer offers: choose a section, select a section's whole range, choose a track lane, add lanes to the
selection, pick a bar on a lane and stretch it into a bar range, clear the selection, scroll, zoom and fit.

**Why this priority**: "Same actions as graphical timeline" is the acceptance of this feature; a pointer-only action
excludes keyboard and screen-reader users (WCAG 2.1.1).

**Independent Test**: For each pointer action of the timeline, the same result (focused section, active and selected
tracks, selected range, viewport, emitted notifications) is reached once by pointer and once by keys on two views of
the same song, and the two end states are compared.

**Acceptance Scenarios**:

1. **Given** the timeline has focus, **When** the user presses Right then Enter, **Then** the next section is focused and its whole range across all tracks is selected, exactly as a click on its marker does.
2. **Given** a focused lane, **When** the user presses Ctrl+Down, **Then** the next lane becomes active and is added to the selection, exactly as Ctrl+click on its header does.
3. **Given** an active lane, **When** the user presses Ctrl+Right twice and then Shift+Right, **Then** a bar cursor moves bar by bar on that lane, and Shift extends the range from the cursor, exactly as a click and Shift+click on bars do.
4. **Given** a selected range, **When** the user presses Esc, **Then** the range is cleared.

---

### User Story 2 - Hear where you are and what the AI is doing there (Priority: P1)

As the user moves by track and section, the timeline tells in words which track and section the cursor is on and the
recorded AI work for that cell: tasks, proposals and candidates with their stored status words and exact note
counts, or that no AI work is recorded there. A full text listing of the arrangement (tracks by sections with task
status) is available on request.

**Why this priority**: Task status is otherwise only drawn on the grid; a textual equivalent is required (WCAG 1.1.1,
1.3.1) and Round 3 forbids invented progress.

**Independent Test**: With a stored overlay (a proposal on one cell, a candidate on another, a task without scope), the
status text for each cell names exactly the stored items and counts; a cell without work says so; the full listing
contains every track, every section and every unscoped item.

**Acceptance Scenarios**:

1. **Given** a proposal touching Bass in the verse, **When** the cursor is on Bass and the verse, **Then** the status text reads the track, the section with its bars, and "1 change pending: proposal ... (staged) +n -n ~n".
2. **Given** no overlay is attached, **When** the cursor moves, **Then** the status says that AI work is shown only for a song workspace and never invents a status.
3. **Given** the user asks for the arrangement listing, **Then** a text lists each track with each section and its recorded work, and the unscoped items.

---

### User Story 3 - The keyboard reference stays true (Priority: P2)

The keyboard reference lists every timeline key with the pointer action it replaces. A test compares the reference
with the timeline's actual keys.

**Independent Test**: The parity table in the reference equals the table the code exposes.

### Edge Cases

- A song without sections: Left/Right and Enter do nothing and say "No sections"; lanes and bars still work.
- A song without tracks: Up/Down do nothing; the status says there are no tracks.
- The bar cursor stops at the first and last bar of the song; extending past them is clamped.
- A failed timeline build (invalid song) shows the error and every key is a safe no-op.
- An overlay built against an older song version marks stale items as stale, never as current.
- Keys must not conflict with window shortcuts of the keyboard action map, and Tab/Shift+Tab/F6 still leave the timeline (no keyboard trap).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every pointer action of the arrangement timeline (marker click, lane header click, Ctrl+click on a lane, click on a bar of a lane, Shift+click, overview click, wheel scroll, Ctrl+wheel zoom, marker tooltip) MUST have a keyboard equivalent that reaches the same end state.
- **FR-002**: Enter or Space on the focused section MUST select its whole range across all tracks.
- **FR-003**: Ctrl+Up/Ctrl+Down MUST move the active lane and add it to the selection.
- **FR-004**: Ctrl+Left/Ctrl+Right MUST move a bar cursor on the active lane's tracks (a one-bar range); Shift+Left/Right MUST extend from the cursor's anchor, also when no pointer click set it.
- **FR-005**: The timeline's status text (its spoken description) MUST name the active track, the focused section with its bars, the bar cursor, and the recorded AI work for that track and section in stored status words and exact counts, or say none is recorded, or that no workspace overlay is available.
- **FR-006**: A full textual listing of the arrangement (tracks by sections with recorded work, plus unscoped items) MUST be available from the timeline and from the agent overlay panel.
- **FR-007**: A Qt-free parity table MUST list each pointer action with its keys; the keyboard reference MUST match it (checked by a test).
- **FR-008**: The agent overlay panel's grid MUST be navigable by arrow keys with each cell's text as its spoken name, and selecting a cell by keyboard MUST list the same ids as a click.
- **FR-009**: The new keys MUST NOT conflict with window shortcuts, and focus traversal (Tab, F6) MUST still leave the timeline.
- **FR-010**: Ctrl+L MUST put a full arrangement listing into the timeline's spoken description until the next navigation key.

### Non-functional requirements

- **NFR-001**: No song changes, no network; the wording lives in the Qt-free core, the keys in the GUI layer.
- **NFR-002**: Existing timeline tests and keys keep working unchanged.

### Key Entities

- **Parity entry**: action, pointer gesture, keys, end state compared.
- **Cell status**: track name, section label and bars, items (kind, id, status, counts, stale), or none.

### Non-goals

- Piano-roll accessibility (MG-530). Live announcements policy (MG-537). Narrator walkthroughs (owner-pending, MG-540). Editing the song from the timeline.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the timeline's pointer actions have a keyboard equivalent with an identical end state in the test.
- **SC-002**: For every cell of the fixture, the status text names exactly the stored items and counts (0 invented, 0 missing).
- **SC-003**: The keyboard reference and the code's parity table differ in 0 rows.
- **SC-004**: 0 new key conflicts and 0 keyboard traps in the existing keymap and focus tests.

## Assumptions

- The timeline status text is exposed as the view's accessible description (MG-433 behaviour) and is what a screen reader reads; no Narrator session was run.
- The overlay is supplied by the host (the agent overlay panel or the studio shell); without one, the status says so.
- English wording only.
