# Feature Specification: MG-423 Velocity lane

**Feature Branch**: `worktree-agent-af14609098ad1970f` (spec directory `423-mg-423-velocity-lane`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-423 Velocity lane: Show/edit selected notes' velocity and group ramps. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Bounds 1..127 and preserve note identity; audition updates. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered roll can change the selection's velocity only by fixed keyboard steps (MG-414). Musicians
shape dynamics visually: a lane under the roll shows one bar per note of the edited tracks, aligned with the roll's
time axis, whose height is the note's velocity. They drag bars to change velocity, draw a ramp across a group
(crescendo/decrescendo), and hear the changed note while they adjust it.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which edit carries per-note velocity values? → A: A new edit kind "velocity values" with one (note ID, new velocity) pair per target (like the MG-417 timing edit); the existing uniform-delta velocity edit (MG-414 keys) is unchanged. Validation refuses values outside 1..127 (pianoroll.velocity_out_of_range) and edits that change nothing; IDs, owning tracks, scope and locks are checked as for every edit.
- Q: Which notes appear in the lane and which can be edited? → A: Bars are shown for every visible note of the roll; only notes of tracks in the current edit scope that are not locked are editable; the others are context bars (hatched pattern, never hit as editable), mirroring the roll's focus rules.
- Q: Does dragging an unselected bar change the selection? → A: Yes: like the roll, pressing an unselected editable bar selects that note (replacing the selection); a cancelled drag restores the previous selection (MG-421 rule).
- Q: What does "audition updates" mean for the test? → A: The lane drives the same replaceable audition output as the MG-416 keyboard (in the studio, the MG-520 transport path via the MG-421 bridge): on press the pressed note sounds at its previewed velocity; each change of the previewed velocity re-sounds it (note-off then note-on); release/cancel/Escape/focus loss/destruction end with note-off. Tested with a recording output; no device or listening claims.
- Q: How is the ramp line mapped to notes? → A: The line from the press point to the release point gives velocity v(t) linear in time between the two ticks; affected notes are the selected editable notes whose start lies between the two ticks (inclusive); value = round half away from zero, clamped to 1..127. The keyboard ramp (R) uses the first and last selected notes' current velocities as the line's ends.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See and drag velocities (Priority: P1)

Below the roll, a velocity lane shows a bar at each note start of the editable tracks (selected notes emphasised by
outline and fill pattern, not only colour), with the same horizontal zoom and scroll as the roll. Dragging a bar
vertically changes that note's velocity; if the note is selected, every selected note changes by the same amount,
keeping their differences, and the change stops when any of them reaches 1 or 127; holding Alt lets each note continue
to its own limit (differences then change). A live text states the change. Releasing commits one undoable edit; Escape or focus loss
cancels with no change.

**Why this priority**: Core of the feature; bounds and identity acceptance.

**Independent Test**: For random drags, every resulting velocity is within 1..127, the notes keep their IDs, start,
length and pitch, and exactly one edit is produced per completed drag.

**Acceptance Scenarios**:

1. **Given** a note of velocity 80, **When** its bar is dragged to the top of the lane, **Then** its velocity becomes 127 (never more).
2. **Given** three selected notes 10, 60, 120, **When** one is dragged down by 30, **Then** they become 1, 51, 111 (the group stops when the lowest reaches 1); **with Alt held** they become 1, 30, 90.
3. **Given** a drag in progress, **When** Escape is pressed, **Then** nothing changes.

---

### User Story 2 - Ramp a group (Priority: P1)

With several notes selected, the musician draws a line across the lane (ramp gesture) or uses the ramp command: the
selected notes inside the line's time span get velocities interpolated linearly along the line by their start time,
rounded to whole values and kept within 1..127. One undoable edit.

**Why this priority**: "Group ramps" in the scope.

**Independent Test**: For random groups and random lines, each note's new velocity equals the rounded linear
interpolation at its start (clamped), and notes outside the span or not selected are unchanged.

---

### User Story 3 - Hear the change (Priority: P2)

While a bar is dragged, the dragged note's pitch sounds at the previewed velocity through the roll's audition output;
when the value changes the note is re-sounded at the new velocity; release, cancel, Escape or focus loss always stop it.

**Why this priority**: "Audition updates" in the acceptance.

**Independent Test**: The audition output receives note-on with the previewed velocity on press and on each value
change (preceded by the previous note-off), and a final note-off on release/cancel; never two notes at once.

---

### User Story 4 - Keyboard (Priority: P2)

With the lane focused: Up/Down change the selection's velocity by 1 (Shift: 10), clamped per note; R applies a ramp
from the first to the last selected note's current velocity; Home/End select the previous/next note bar. Each change
is one undoable edit.

### Edge Cases

- No editable notes: the lane is empty and says so; no edit possible.
- Locked notes/tracks and context (ghost) tracks: shown as context bars (not editable); a lock applied before release refuses the edit.
- All selected notes at the same start: a ramp gives them the line's value at that start.
- A drag that ends where it started: no edit.
- Overlapping bars at one tick: the front-most selected note wins; otherwise the active track's note with the lowest ID.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lane MUST show one bar per visible note of the roll's tracks, aligned with the roll's horizontal axis, with bar height proportional to velocity (1..127) and editable/selected/context state shown by pattern or outline in addition to colour.
- **FR-002**: Dragging a bar MUST preview and, on release, commit one edit setting velocities: the pressed note, or all selected notes when it is selected, by the same delta limited so that no note leaves 1..127 (differences kept); with Alt held, by the delta clamped per note to 1..127.
- **FR-003**: A ramp (line gesture or command) MUST set each affected selected note to the rounded (half away from zero) linear interpolation of the line at the note's start, clamped to 1..127, as one edit.
- **FR-004**: Edits MUST change only velocity: note IDs, track, start, length, pitch and articulation unchanged; values outside 1..127 refused by the edit path (pianoroll.velocity_out_of_range).
- **FR-005**: Escape, focus loss, a scope change or a song change MUST cancel a lane drag with no edit.
- **FR-006**: The lane MUST audition the dragged note at the previewed velocity on press and on every change of the previewed value, with note-off before each re-trigger and on release/cancel/focus loss/destruction.
- **FR-007**: Keyboard commands (Up/Down ±1, Shift ±10, R ramp, Home/End bar focus) MUST produce at most one edit each.
- **FR-008**: Edits MUST go through the roll's edit path (one undo step; one workspace version in workspace mode) with scope and locks re-checked at apply.

### Non-functional Requirements

- **NFR-001**: Lane geometry, gestures, ramp computation and audition state MUST be Qt-free core logic.
- **NFR-002**: No network, no new persistence; audition is via the existing replaceable audition output.
- **NFR-003**: Existing roll behaviour (including MG-414 velocity keys) MUST be unchanged.

### Non-goals

- Velocity randomisation, release velocity, per-note velocity curves inside a note, controller lanes (MG-424).

### Error states

- pianoroll.velocity_out_of_range, pianoroll.edit_noop (no change), pianoroll.empty_selection (keyboard/ramp without selection), pianoroll.note_locked / track_locked / out_of_scope / scope_changed (apply).

### Data ownership

- Velocities belong to the song and change only through the edit sink; lane drag, ramp line and audition state are transient view state. Only the musician's gestures and keys change velocities.

### Key Entities

- **Velocity bar**: note ID, track, x position, velocity, state (selected, editable, context).
- **Velocity edit**: per-note new velocity for the target note IDs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 2,000 random drags and ramps, 100% of resulting velocities are within 1..127 and 100% of notes keep ID, track, start, length, pitch and articulation.
- **SC-002**: 100% of ramp results equal the reference interpolation.
- **SC-003**: 100% of audition sequences alternate note-on/note-off with no two notes sounding, and end silent.
- **SC-004**: Every completed gesture or key press produces at most one undo step; undo restores the song byte-identically.

## Assumptions

- Conventions per sources in range S610..S619 (two for this feature).
- The lane is a companion widget of the layered roll (like the MG-416 keyboard) and is not wired into the main window.
