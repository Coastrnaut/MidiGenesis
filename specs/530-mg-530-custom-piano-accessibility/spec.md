# Feature Specification: MG-530 Custom piano accessibility

**Feature Branch**: `530-mg-530-custom-piano-accessibility`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-530 Custom piano accessibility: Expose viewport note/selection virtual accessibility or equivalent accessible note list. Acceptance: Keyboard edit and screen-reader accessible note identity/position/pitch."

**Dependency and context**: MG-529 (accessible naming) is merged on main. The layered piano roll already has keyboard paths for every note operation (MG-413 nudge and velocity, MG-414 select all and bulk scope, MG-419 note cursor and selection, MG-420 create, MG-421 move and edge resize, delete). Those paths change the song through one edit sink, but the roll is one custom-painted surface: assistive technology receives only the roll's name and a long description, never the notes themselves. This feature exposes the notes. The concurrent MG-426..431 work (drum lanes, proposal overlay, playhead, optional accelerated backend, large-score performance) touches the same widget and is merged first; this feature keeps its own code in new files and adds only small hooks to the roll.

## Clarifications

### Session 2026-12-01

Resolved autonomously as documented, reversible defaults (round 3 rules). None is an owner approval. Owner blocker: none for the automated scope; the Narrator and Accessibility Insights walkthroughs stay owner-pending under MG-540/MG-541.

- Q: Should the notes be exposed as virtual child items of the roll, or as a separate note-list widget? → A: Virtual child items of the roll's own accessibility interface (the checklist's A11Y-16 design), with the roll's value summarising the cursor note. No second widget, so there is one selection and one focus target; the wording function is reusable if a list view is wanted later.
- Q: How is a note's length worded? → A: In beats of the meter in force at the note's start (the meter's denominator note), as a whole number or reduced fraction ("1 beat", "1/2 beat", "3 1/2 beats"), followed by the exact tick count in parentheses.
- Q: How are drum-track notes named? → A: By pitch name and number like any note; when the MG-426 drum lane naming is present on the track, the drum name is added after the number ("D2 (38) Acoustic Snare"). Without it, no drum name is invented.
- Q: Which key switches the active track inside the roll, and what happens to the edit scope? → A: Alt+Down selects the next visible editable track, Alt+Up the previous one (wrapping, song order); in focus mode the edit scope follows the new active track; in multi-track mode only the draw track and the active layer change. Today Alt+Up/Down fall through to the plain pitch nudge, which is replaced; the old behaviour stays available on Up/Down.
- Q: How many items are exposed when many notes are in view? → A: At most 512, earliest first; the cursor note is always included; the roll value says when the cap applies. The cap is a constant checked at compile time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear the notes in view (Priority: P1)

A screen-reader user opens a song and moves focus into the piano roll. The roll exposes each note in the current view as its own accessible item. Each item says which note it is (pitch name and MIDI number), where it is (bar and beat), how long it is, its velocity, its track (number and name), and its state: selected, locked, context (not editable in the current scope) or the note cursor. The user can walk the items with the screen reader's own navigation and hear the same facts that a sighted user sees.

**Why this priority**: Without per-note items the roll is a single opaque picture to assistive technology (WCAG 4.1.2; checklist A11Y-16).

**Independent Test**: Load a fixture song with known notes, set a known viewport and query the roll's accessibility interface. The item count equals the number of notes whose rectangles intersect the view (plus the note cursor when it is outside), and each item's name matches the expected wording built independently from the fixture.

**Acceptance Scenarios**:

1. **Given** a fixture with notes C4 at bar 1 beat 1 and E4 at bar 2 beat 3 on track 1 "Piano", **When** both are in view, **Then** the roll has 2 note items in time order and the first is named like "C4 (60), bar 1 beat 1, length 1 beat, velocity 96, track 1 Piano".
2. **Given** a note of a context track in focus mode, **When** it is inspected, **Then** its name says "context, not editable" and it is not marked selectable.
3. **Given** a locked note, **When** it is inspected, **Then** its name says "locked".
4. **Given** the user scrolls or zooms, **When** the roll is queried again, **Then** the items reflect the new view, and items of notes that left the view are no longer valid.

---

### User Story 2 - The note cursor and selection are announced (Priority: P1)

The user moves the note cursor with Ctrl+arrow keys, toggles selection with Ctrl+Space, and extends with Ctrl+Shift+arrows. Each move reports the cursor note to assistive technology as the focused item, and each selection change reports the selection, without moving keyboard focus out of the roll. The roll's value states the cursor note and the selection count, so a screen reader that only reads the focused control still hears the current note.

**Why this priority**: Keyboard editing is useless without knowing which note is the target (A11Y-06).

**Independent Test**: An installed accessibility update handler records events while keys are sent. Each cursor step produces a focus event naming the cursor note's item; each selection change produces a selection event; keyboard focus stays on the roll.

**Acceptance Scenarios**:

1. **Given** focus in the roll and no cursor, **When** Ctrl+Right is pressed, **Then** the first note becomes the cursor, a focus event for its item is raised, and the item is marked focused and selected.
2. **Given** a selection of 2 notes, **When** Escape clears it, **Then** a selection event is raised and no item is marked selected.
3. **Given** the cursor note is outside the view, **When** the roll is queried, **Then** the cursor note is still present as an item marked "outside the view" (so it is never lost) .

---

### User Story 3 - Every edit is possible from the keyboard and reported in words (Priority: P1)

Using only the keyboard, the user creates a note, selects it, moves it in time and pitch, resizes both edges, changes velocity, deletes it and switches track. After each edit, the item's name changes to the new facts and an accessible value-change event is raised. Refused edits (locked note, context track) give a text reason. The drag-only operations have key alternatives (WCAG 2.5.7; A11Y-13).

**Why this priority**: Acceptance requires keyboard edit with screen-reader access to identity, position and pitch.

**Independent Test**: A keyboard-only script on a fixture performs create, select, move, resize, velocity, delete and active-track switching with key events only; after each step the song and the item names match an independent oracle, and a refusal produces a status text.

**Acceptance Scenarios**:

1. **Given** a cursor note C4, **When** Up is pressed, **Then** the note becomes C#4 in the song and its item's name starts "C#4 (61)".
2. **Given** a locked note under the cursor, **When** Up is pressed, **Then** nothing changes and the status text names the lock.
3. **Given** two tracks, **When** the user switches the active track with the documented key, **Then** the edit scope follows and the roll's value names the new active track.

### Edge Cases

- No song loaded: the roll has 0 items and its value says "No notes".
- An empty view: 0 items; the value says the number of notes in the song and that none are in view.
- Many notes in view: the item count is capped (default 512) to keep assistive technology responsive; the value states the cap and how many notes are in view, and the cursor note is always included. The note list stays complete through keyboard cursor navigation, which reaches every note.
- Overlapping notes: each note is its own item; order is time, then pitch (high to low), then track, then note ID, so it is deterministic.
- Hidden tracks: their notes are not items (they are not drawn).
- A note deleted or moved to another track: its item becomes invalid and is never reused for another note.
- The scene changes (song edit, undo): items are rebuilt; names never show stale facts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST expose one accessible child item per visible note in the current view, ordered by start, pitch (high first), track, note ID, plus the cursor note when outside the view; at most a documented cap of items.
- **FR-002**: Each item's name MUST state pitch name and number (plus the drum name when the track has drum naming), bar and beat (1-based, variable meter aware), length in beats of the meter at the start and in ticks, velocity, track number and name; and states: cursor, selected, locked, context, outside view.
- **FR-003**: Each item MUST expose a role, a screen rectangle equal to the drawn note rectangle (clipped to the roll), and the states selectable, selected, focused (cursor) and read-only (locked or context).
- **FR-004**: The roll's accessible value MUST state the cursor note (or "No note cursor"), the selection count, the active track and the count of notes in view.
- **FR-005**: Cursor moves MUST raise a focus event for the cursor item; selection changes MUST raise a selection event; applied edits and scene changes MUST raise a value-change event for the roll; keyboard focus MUST stay on the roll.
- **FR-006**: The note wording MUST come from a Qt-free function so the same text serves other views (note list, MCP, Studio 2.0) and is tested in the core-only build.
- **FR-007**: Every note operation (create, select, move, resize both edges, velocity, delete, switch active track) MUST have a keyboard path; the paths already present are kept unchanged and documented; a missing one (active-track switching inside the roll: Alt+Down next, Alt+Up previous visible editable track) is added and documented in the keyboard reference.
- **FR-008**: Items MUST become invalid when their note leaves the view or the scene; an item is never re-bound to a different note.
- **FR-009**: Exposing items MUST NOT change the song, the selection or the viewport, and MUST NOT write anything.

### Non-functional requirements

- **NFR-001**: Building the item list is limited to the view (interval index query) and the cap; no per-note widget.
- **NFR-002**: Qt-free core stays free of Qt and network; no network at all.
- **NFR-003**: Existing layered-roll tests and the MG-529 naming scan stay green.
- **NFR-004**: Items expose only what the roll already shows (note facts, track number and name); nothing is logged, persisted or sent anywhere. The keyboard reference, capability map and UX inventory are updated with the new key and items.

### Key Entities

- **Accessible note**: note ID, track ID, wording, state flags, rectangle. Derived, never persisted.
- **Roll accessibility summary**: cursor note wording, selection count, active track, notes in view, cap note.

### Non-goals

- Screen-reader speech claims: no Narrator or Accessibility Insights run (MG-540, owner pending).
- Accessible items for the arrangement timeline (MG-531) or the velocity lane.
- Localized wording beyond the existing translation process.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the fixture views, 100% of in-view notes have exactly one item and 0 items exist for notes out of view (except the cursor note).
- **SC-002**: 100% of item names match the independent oracle wording for pitch, bar/beat, length, velocity, track and states.
- **SC-003**: A keyboard-only script completes all 7 note operations with 0 pointer events, and after each the item names match the song.
- **SC-004**: Each cursor step yields exactly 1 focus event and keyboard focus changes 0 times.

## Assumptions

- Qt's Windows bridge turns the roll's accessibility interface and its children into UI Automation elements; this is verified through Qt's interface on the offscreen platform only. No screen reader was run.
- Default cap of 512 items; a documented, reversible default.
- English wording only; localization follows the existing translation process.
