# Feature Specification: MG-415 Overlap selection

**Feature Branch**: `worktree-agent-a3091436b3dde4677` (spec directory `415-mg-415-overlap-selection`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-415 Overlap selection: Provide cycling/pick list when notes overlap at same pitch/tick. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No ambiguous edit; keyboard accessible selection. Preserve existing functionality and approved Round 3 decisions."

**Context**: Notes can lie on top of each other at the same pitch and time (doubled notes in one track, or notes of
several tracks in multi-track mode). Until now a click picked the front-most note silently. This feature makes the
choice explicit whenever more than one editable note is under the pointer.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Is a resize-handle hit on one of two overlapping notes ambiguous too? → A: Yes. Any press with two or more editable in-scope candidates and none selected opens the pick list, whatever the part (body or end).
- Q: Does picking immediately start a drag? → A: No. Picking only selects; the musician then drags (which is now unambiguous because a candidate is selected). This keeps "one gesture, one edit".
- Q: What does the pick list look like for screen readers? → A: A focusable single-select list (accessible name "Overlapping notes", one text item per candidate) that takes keyboard focus when it opens and returns focus to the roll when it closes; behaviour follows the listbox keyboard pattern (S503).
- Q: How is "no ambiguous edit" demonstrated? → A: Qt-free randomized driver on songs with forced duplicates (same pitch and start) across and within tracks: for each press, if the oracle sees >= 2 editable unselected candidates the result must be a pick list and the following move/release must yield no edit; every produced edit's targets must equal the explicit selection at that time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Never edit a guessed note (Priority: P1)

The musician presses on a spot where two editable notes overlap and starts dragging. Instead of moving whichever note
happens to be on top, the roll stops and shows a pick list of the overlapping notes. Nothing moves until the musician
chooses one.

**Why this priority**: Acceptance criterion: no ambiguous edit.

**Independent Test**: Over random songs with many exact and partial overlaps and random gestures, every press on a
pixel with two or more editable, unselected candidates produces a pick list and no edit; every edit's targets are
notes the musician selected explicitly.

**Acceptance Scenarios**:

1. **Given** two editable notes overlapping under the pointer and neither selected, **When** the musician presses and drags, **Then** no note changes and a pick list of both notes (front first) is offered.
2. **Given** a pick list, **When** the musician picks one note, **Then** only that note is selected and a following drag moves only it.
3. **Given** one of the overlapping notes is already selected, **When** the musician presses there, **Then** that note is used without a pick list (the choice was already made).
4. **Given** only one editable note under the pointer (others are context or locked), **When** pressed, **Then** no pick list is needed.

---

### User Story 2 - Choose with the keyboard (Priority: P1)

The pick list can be operated entirely with the keyboard: Down/Up (or Tab/Shift+Tab) move through the candidates,
Home/End jump to the first/last, Enter picks, Escape cancels. Each entry is announced as text (track, pitch name,
start and end, velocity), and the highlighted candidate is outlined in the roll.

**Why this priority**: Acceptance criterion: keyboard accessible selection.

**Independent Test**: Open a pick list, cycle with Down/Up and Tab including wrap-around, accept with Enter, cancel
with Escape; the selection equals the highlighted entry; entries have readable text.

**Acceptance Scenarios**:

1. **Given** a pick list of three notes, **When** Down is pressed three times, **Then** the highlight wraps back to the first entry.
2. **Given** a highlighted entry, **When** Enter is pressed, **Then** that note becomes the only selection and the list closes.
3. **Given** an open list, **When** Escape is pressed, **Then** the list closes and the selection is unchanged.

---

### User Story 3 - Cycle with repeated clicks (Priority: P2)

Clicking again at the same spot while the pick list is open moves the highlight to the next candidate (as in common
drawing tools), so a mouse user can cycle without moving to the list.

**Why this priority**: Faster mouse path; optional convenience.

**Independent Test**: Repeated presses at the same pixel advance the highlight and wrap.

### Edge Cases

- Additive (Ctrl) press on an overlap with no candidate selected: pick list; picking toggles the chosen note in the selection.
- Pick list opened, then the song changes (undo, another edit): the list closes; nothing is applied.
- Candidates that become missing before acceptance: acceptance refused, list closes.
- Overlap of an editable note with context or locked notes only: not ambiguous (only one editable candidate).
- Delete and keyboard edits act on the explicit selection only; they never open a pick list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a press finds two or more editable candidates in the edit scope and none of them is selected, the roll MUST NOT start a drag or edit and MUST offer a pick list of exactly those candidates, front-most first.
- **FR-002**: When at least one of the overlapping candidates is selected, the press MUST use the selected candidate (no pick list).
- **FR-003**: Picking an entry MUST make it the only selection (or toggle it, for an additive press) and close the list; no edit results from picking.
- **FR-004**: The pick list MUST be keyboard operable: Down/Up and Tab/Shift+Tab cycle with wrap, Home/End jump, Enter picks, Escape cancels.
- **FR-005**: Each entry MUST have a text description: note ID, track, pitch name and number, start-end ticks, velocity.
- **FR-006**: Repeated presses at the same position while the list is open MUST advance the highlight.
- **FR-007**: Any song or scope change while the list is open MUST close it without applying anything.
- **FR-008**: Focus and multi-track behaviour (MG-413, MG-414) and earlier checks MUST be unchanged for unambiguous presses.

### Non-functional Requirements

- **NFR-001**: The ambiguity rule and pick-list state are Qt-free core logic; the widget only presents the list.
- **NFR-002**: No network, no file writes, no song change from opening, cycling or picking.

### Non-goals

- Lasso/marquee selection, picking context notes for editing, choosing among overlapping notes by z-order commands.

### Error states

- pianoroll.pick_stale (picked note no longer exists or left the scope).

### Data ownership

- Pick-list state and highlight are transient gesture state; the song is untouched.

### Key Entities

- **Pick list**: candidates (note, track, description), highlighted index, additive flag, press position.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 2,000 random gestures on songs with overlaps, 0 edits target a note that was not explicitly selected, and 100% of presses on ambiguous spots with no selected candidate open a pick list.
- **SC-002**: The full pick-list workflow (open, cycle, wrap, pick, cancel) completes with keyboard input only.
- **SC-003**: Opening, cycling and picking change the song 0 times.

## Assumptions

- "Same pitch/tick" is interpreted as candidates under the same pointer position (same pitch row, overlapping time), which includes exact duplicates and partial overlaps.
- Sources: S503 (WAI-ARIA APG listbox keyboard interaction), S502/S505 for no-surprise editing.
