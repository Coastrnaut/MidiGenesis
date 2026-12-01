# Feature Specification: MG-413 Focus mode

**Feature Branch**: `worktree-agent-a3091436b3dde4677` (spec directory `413-mg-413-focus-mode`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-413 Focus mode: Default single active track editing with contextual other notes visible. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Click/drag/delete cannot modify inactive tracks. Preserve existing functionality and approved Round 3 decisions."

**Context**: First editing workflow of the layered roll (MG-407..MG-412 are display and hit testing). Edits go through
the existing studio document undo path for now; the durable workspace service (MG-322+) replaces it behind the same
seam (MG-327). The new roll is not part of the main window's default layout yet.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which scope is checked at apply time: the one when the gesture started or the current one? → A: Both. The edit records the scope token at gesture start; the sink recomputes the current scope from the current song and layer settings and refuses with "scope changed" if they differ (a lock or active-track change during a drag cannot be bypassed).
- Q: How is "cannot modify inactive tracks" demonstrated beyond examples? → A: A Qt-free randomized gesture driver (at least 2,000 gestures: click, additive click, body drag, end drag, delete, escape) over random songs and layer settings compares every inactive track before and after; plus widget-level tests with real mouse/key events through the studio document.
- Q: What happens to the old StudioDocument undo path when the workspace service lands? → A: The roll talks only to an edit-sink interface; the studio-document sink is today's implementation; MG-327 provides a workspace sink. No caller other than the sink touches the document.
- Q: Is selection persisted or part of the song? → A: No. Selection and drag state are transient view state of the gesture controller.
- Q: Does a locked note inside the active track stop the whole drag when it is part of a multi-note selection? → A: Yes. The edit is refused as a whole (all-or-nothing) with the locked note named; locked notes can still be selected for inspection but never changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit only the active track (Priority: P1)

The musician makes the bass the active track. Clicking a bass note selects it; dragging it moves it (time and pitch);
dragging its right end changes its length; pressing Delete removes the selected bass notes. Notes of the drums and
chords stay visible as context the whole time and nothing the musician clicks, drags or deletes changes them.

**Why this priority**: Acceptance criterion: click/drag/delete cannot modify inactive tracks; focus is the default.

**Independent Test**: Run every gesture (click, drag body, drag end, delete, additive click) at notes of the active
track, context notes, overlaps and empty space; after each, inactive tracks are byte-identical to before and only
active notes may have changed.

**Acceptance Scenarios**:

1. **Given** focus mode with track B active, **When** the musician drags a B note by one beat and up two semitones, **Then** exactly that note moves and one undoable edit is recorded.
2. **Given** a context note of track C under the pointer, **When** the musician clicks or drags there, **Then** no note changes, the selection does not include the C note, and the musician is told the note belongs to track C and that track C must be made active to edit it.
3. **Given** a selection, **When** Delete is pressed, **Then** only selected notes of the active track are removed, in one undoable edit.
4. **Given** an active note overlapping a context note, **When** the musician drags at the overlap, **Then** the active note moves and the context note does not.

---

### User Story 2 - One gesture, one edit (Priority: P1)

However many pointer movements a drag has, the song changes once, when the drag is released; during the drag only a
preview is shown; cancelling (Escape) leaves the song unchanged; one undo restores the state before the gesture exactly.

**Why this priority**: Round 3 rule: one gesture commits one edit; drag state is transient.

**Independent Test**: Drive a drag with 50 intermediate movements; the document reports exactly one change and one
undo step; undo restores the exact previous song; Escape during a drag yields zero changes.

**Acceptance Scenarios**:

1. **Given** a drag with many movements, **When** released, **Then** the song changed once and undo restores the exact prior song.
2. **Given** a drag in progress, **When** Escape is pressed, **Then** nothing changes and the preview disappears.
3. **Given** a click without movement, **When** released, **Then** only the selection changes (no song change).

---

### User Story 3 - Locks and stale state are refused safely (Priority: P2)

If the active track or a note is locked, or the active track was changed, hidden or locked between the start and the
end of a gesture, the edit is refused with a clear reason and the song is unchanged.

**Why this priority**: Constitution: locks and scope checks precede every mutation.

**Independent Test**: Lock the active track, lock a note, change the active track during a drag, delete a target note
before applying; each case produces a typed refusal and no change.

**Acceptance Scenarios**:

1. **Given** a locked note in the active track, **When** the musician tries to drag it, **Then** the drag is refused ("note is locked") and nothing changes.
2. **Given** the active track becomes locked or another track becomes active before release, **When** the drag is released, **Then** the edit is refused because the scope changed.
3. **Given** no active track, **When** any gesture is made, **Then** nothing can be edited and the reason is shown.

### Edge Cases

- Drags that would move a note before the start, below pitch 0 or above 127, or shrink it below 1 tick are clamped during the gesture so the result stays valid.
- Additive click (Ctrl) toggles a note in the selection; it never adds a context note.
- Selection is cleaned when the song or the active track changes (notes that disappeared or left the scope are dropped).
- Delete with an empty selection does nothing.
- Hidden active track: no editing; context still visible.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Focus mode MUST be the default edit mode of the layered roll; its edit scope is the active track only, and only when it is visible, editable and not locked.
- **FR-002**: Click, drag (move), end-drag (resize), additive click and Delete MUST only select or change notes of tracks in the edit scope; context notes are never selected or changed.
- **FR-003**: A gesture on a context note MUST produce no change and a message naming the owning track and how to edit it.
- **FR-004**: Each completed gesture MUST produce at most one edit; pointer movements only update a transient preview.
- **FR-005**: Escape MUST cancel an active drag with no change.
- **FR-006**: Before applying, every edit MUST verify every target note ID exists, still belongs to the recorded track, the track is in the current scope (scope unchanged since the gesture), and neither track nor note is locked; on any failure nothing changes and a typed reason is returned.
- **FR-007**: Applied edits MUST be one undoable step labelled with the action and the number of notes and tracks.
- **FR-008**: Gesture results MUST stay valid (tick >= 0, pitch 0..127, length >= 1) by clamping during the gesture.
- **FR-009**: The edit path MUST go through one replaceable sink (today the studio document; later the workspace service, MG-327).
- **FR-011**: The roll MUST expose the current mode and active track as text (accessible description and a status
  string, e.g. "Focus: editing track 6 only"), in addition to the visual foreground/ghost distinction.
- **FR-010**: Existing behaviour preserved: the old single-track roll and the main window default layout are unchanged; MG-407..MG-412 checks keep passing.

### Non-functional Requirements

- **NFR-001**: Gesture logic and edit validation are Qt-free core code; the widget only forwards input and paints.
- **NFR-002**: No song write per pointer movement; no network; no file writes by the roll.
- **NFR-003**: Keyboard: Delete and Escape work when the roll has keyboard focus; the roll is focusable.

### Non-goals

- Multi-track editing and scope confirmation (MG-414), overlap pick list (MG-415), snapping/quantise, lasso, duplication, velocity lanes, audition, main-window integration.
- Durability: edits live in the document's in-memory undo history and are saved by the existing document save; the
  durable workspace transaction path is MG-327.

### Error states

- Typed reasons: no edit scope (no active track / hidden / not editable / locked track), context note, locked note, scope changed, note missing, note moved to another track, out of range (should not occur after clamping).

### Data ownership

- The song owns notes; the layer model owns active/visible/editable; the gesture controller owns transient selection and drag state (never persisted); the document (later the workspace) owns history.

### Key Entities

- **Edit scope**: mode, target track IDs, exclusions with reasons, canonical token.
- **Note edit**: kind (move, resize, delete), targets (note ID + track ID), deltas, scope token, label.
- **Gesture state**: idle / pressed / dragging, selection, preview deltas.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 2,000 random gestures on random songs, inactive tracks are byte-identical after 100% of gestures.
- **SC-002**: A drag with 50 movements yields exactly 1 song change and 1 undo step; undo restores the exact prior song in 100% of runs.
- **SC-003**: 100% of refusal cases (locked note, locked/hidden/changed scope, missing note) leave the song unchanged and report the specific reason.

## Assumptions

- The active track is chosen in the track layer model (MG-409); choosing it from the roll (e.g. via the context-note message) is a later UI feature.
- Drag threshold 3 pixels before a press becomes a drag; time deltas are exact ticks under the pointer (snapping arrives later).
- Sources: S502 (Qt undo commands: one command per completed action, merging), S504 (mode errors: make the mode visible), S426, S500.
