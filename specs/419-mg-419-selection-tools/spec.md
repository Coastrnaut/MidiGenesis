# Feature Specification: MG-419 Selection tools

**Feature Branch**: `worktree-agent-ac7c9ba5d07f9f204` (spec directory `419-mg-419-selection-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-419 Selection tools: Lasso, range, shift/control selection, note IDs and clear selection. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Keyboard and mouse equivalence; visible selection count. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll can select notes by clicking (MG-413), Ctrl-toggling and Ctrl+A (MG-414) and picking
overlaps (MG-415). Musicians also need to select many notes at once (a dragged rectangle, a time range), extend or
toggle selections with Shift/Ctrl, select by stable note IDs (from other views, the timeline range or tools), clear
the selection, see how many notes are selected, and do all of it from the keyboard too. The selection is shared with
the other views through the studio's shared selection model (MG-434/MG-435).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Does the shared selection model hold notes today? → A: No (tracks and a time range only). This feature adds a note-ID set to it (view state, never persisted, same change notification); the timeline's range notes are adopted by the roll when a range is set.
- Q: What is the note order for Ctrl+Left/Right? → A: Scope notes ordered by (start, pitch, ID); Up/Down choose, among notes overlapping the cursor note's start tick, the next higher/lower pitch, otherwise the note with the nearest start among higher/lower pitches (ties: lower ID).
- Q: How is equivalence demonstrated? → A: A Qt-free driver builds random target sets reachable by mouse (lasso, range, Shift/Ctrl clicks) and reproduces each with keyboard commands only (cursor stepping and Ctrl+Space toggles, Home/End range extensions) and vice versa, comparing ID sets; a widget test repeats a smaller set through real key and mouse events and checks the visible count after each step.
- Q: Where is the count drawn? → A: Bottom-left text in the roll's label layer (with a background), plus the accessible description and status text; visible whether or not the roll has focus.
- Q: What happens to the note cursor without a selection? → A: The first Ctrl+Right/Up/Down puts the cursor on the first scope note in (start, pitch, ID) order (Ctrl+Left: the last one).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select many notes at once (Priority: P1)

Dragging on empty space draws a selection rectangle (lasso); on release, every editable note of the edit scope that
the rectangle touches is selected. Dragging with Alt on empty space selects a time range: every editable note of the
scope that starts inside the dragged time span, at any pitch. Shift adds to the current selection, Ctrl toggles the
notes inside, no modifier replaces it.

**Why this priority**: Core of the feature (lasso, range, Shift/Ctrl).

**Independent Test**: For random songs and rectangles/ranges, the selected set equals an independent oracle (rectangle
intersection / start-in-range over editable in-scope notes) combined with the previous selection by the mode.

**Acceptance Scenarios**:

1. **Given** no selection, **When** the musician drags a rectangle over three notes of the active track and one context note, **Then** the three notes are selected and the context note is not.
2. **Given** two notes selected, **When** Shift+drag over two others, **Then** four notes are selected.
3. **Given** four notes selected, **When** Ctrl+drag over two of them and one other, **Then** the two are deselected and the other selected.
4. **Given** notes across the song, **When** Alt+drag from bar 2 to bar 3, **Then** every scoped note starting in that span is selected, regardless of pitch or vertical drag extent.
5. **Given** a drag smaller than the drag threshold on empty space without modifiers, **Then** the selection is cleared (as before).

---

### User Story 2 - Same selection from the keyboard (Priority: P1)

Ctrl+Right / Ctrl+Left move a note cursor to the next / previous note (in time order) and select only it; Ctrl+Up /
Ctrl+Down move to the next higher / lower note at or nearest the cursor's time; adding Shift extends the selection
instead of replacing it; Ctrl+Space toggles the cursor note; Ctrl+Shift+End / Ctrl+Shift+Home extend the selection
from the cursor to the last / first note (a keyboard range); Escape clears the selection; Ctrl+A selects all. Every
selection that can be made with the mouse can be made with the keyboard and vice versa.

**Why this priority**: Acceptance criterion: keyboard and mouse equivalence.

**Independent Test**: For random target sets reachable by mouse gestures, a keyboard sequence reproduces exactly the
same set, and for random keyboard sequences a mouse sequence (clicks with Ctrl) reproduces the same set.

---

### User Story 3 - See what is selected (Priority: P1)

The roll always shows the selection count as text, e.g. "3 notes selected in 2 tracks" (or "No notes selected"),
inside the roll and in its accessible description, updated after every mouse or keyboard change; the description
lists the note IDs when there are at most 8.

**Why this priority**: Acceptance criterion: visible selection count.

**Independent Test**: After each selection change by mouse or keyboard, the drawn text and the accessible description
equal the summary of the actual selection.

---

### User Story 4 - Select by note IDs and share the selection (Priority: P2)

Another view or tool can select notes by their stable IDs; IDs that are missing, outside the edit scope or locked are
not selected and are reported. The roll's selection is published to the shared selection so other views see the same
notes; a selection published by another view (for example the timeline's range notes) is adopted by the roll for the
notes it may edit.

**Why this priority**: One shared selection across views (Round 3 layout rule); selection by IDs.

**Independent Test**: selectIds with a mix of valid, missing, out-of-scope and locked IDs selects exactly the valid ones
and reports the others with reasons; publishing and adopting through the shared selection round-trips.

### Edge Cases

- Lasso over nothing with Shift or Ctrl: selection unchanged.
- Lasso while a note is under the press point: the press edits/drags the note instead (lasso starts only on empty space).
- Range drag right-to-left: the range is normalised.
- Note cursor on a note that disappears (undo): the cursor moves to the nearest remaining note or none.
- Very large selections (100,000 notes): count text stays correct; ID list omitted.
- Locked notes are never selected by any tool (consistent with MG-413/MG-414).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A drag starting on empty space MUST draw a lasso rectangle and, on release, select the scope's editable notes whose rectangles intersect it, combined with the previous selection by mode: none = replace, Shift = add, Ctrl = toggle.
- **FR-002**: An Alt-drag starting on empty space MUST select the scope's editable notes whose start lies in the dragged time span (normalised), combined by the same modes.
- **FR-003**: Shift+click on a note MUST add it (no toggle); Ctrl+click MUST toggle it (as before); a plain click on empty space MUST clear the selection (as before).
- **FR-004**: The keyboard MUST provide a note cursor with Ctrl+Left/Right/Up/Down (replace) and Ctrl+Shift+arrows (add), Ctrl+Space (toggle cursor note), Ctrl+Shift+Home/End (add all notes from the cursor to the first/last), Escape (clear when no gesture is active), Ctrl+A (all).
- **FR-005**: Any selection reachable by the mouse MUST be reachable by the keyboard and vice versa (same set of note IDs).
- **FR-006**: The selection count MUST be visible as text in the roll and in the accessible description ("N notes selected in M tracks", "1 note selected in 1 track", "No notes selected"), with the note IDs listed when N <= 8.
- **FR-007**: Selecting by note IDs MUST select exactly the IDs that exist, are in the edit scope and are not locked, and report each rejected ID with a reason (missing, out_of_scope, locked).
- **FR-008**: The roll's selection MUST be published to the shared selection (note IDs) on every change and adopt a shared selection set by another view (in-scope editable notes only), without feedback loops.
- **FR-009**: Selection changes MUST NOT change the song or create undo steps.

### Non-functional Requirements

- **NFR-001**: Selection geometry, modes, stepping and summaries MUST be Qt-free core logic.
- **NFR-002**: Lasso and range selection MUST use the scene's interval index (no full scan per mouse move; the preview is the rectangle only).
- **NFR-003**: No network or file writes.

### Non-goals

- Free-form (polygon) lasso, selecting by pitch-row on the keyboard strip, selection filters (velocity, length), saving selections.

### Error states

- pianoroll.select_missing, pianoroll.select_out_of_scope, pianoroll.select_locked (per rejected ID in selectIds' report).

### Data ownership

- Selection is view state shared through the shared selection model; never stored in the song or undo history.

### Key Entities

- **Selection**: ascending note IDs with owning tracks. **Select mode**: Replace, Add, Toggle. **Note cursor**: note ID or none. **Selection summary**: count, track count, ID list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 3,000 random lasso/range gestures, 100% of resulting selections equal the oracle.
- **SC-002**: For at least 1,000 random target selections, the keyboard reproduces the mouse result (and vice versa) exactly.
- **SC-003**: After every selection change in the tests, the visible count equals the actual selection size (0 mismatches).
- **SC-004**: Selection operations change the song 0 times.

## Assumptions

- "Lasso" is a rectangular rubber-band selection as in common piano rolls (S566); a free-form polygon is a non-goal.
- Windows modifier convention: Shift extends, Ctrl toggles (S567); Alt for range keeps Alt's MG-417 meaning only for note drags (snap override), not on empty space.
- Sources S566, S567 (range S560..S569); shared selection model from MG-434/MG-435.
