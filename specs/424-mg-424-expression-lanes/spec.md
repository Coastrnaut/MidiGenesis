# Feature Specification: MG-424 Expression lanes

**Feature Branch**: `worktree-agent-af14609098ad1970f` (spec directory `424-mg-424-expression-lanes`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-424 Expression lanes: Edit sustain, CC, pitch bend and articulation with production export compatibility. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Existing reserved controller policy and event order honored. Preserve existing functionality and approved Round 3 decisions."

**Context**: Songs already hold per-track controller events (control change, pitch bend, channel pressure, program
change) and per-note articulations, and the MG-295 production export maps articulations to keyswitches or controllers
and refuses reserved controllers. The layered roll cannot edit any of this. This feature adds expression lanes under
the roll: sustain pedal, any non-reserved controller, pitch bend, channel pressure, and note articulation, edited
with the same one-edit-per-gesture, lock and scope rules as notes, so that what the musician draws exports unchanged.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How do controller edits reach the single edit path, which today carries note edits only? → A: A new expression edit (track, lane, half-open tick span, replacement points, scope token) is validated and applied by core functions and submitted through a new edit-sink entry point with a default "unsupported" refusal, so existing sink implementations keep compiling; the roll's editor applies it as one StudioDocument step (one workspace version in workspace mode). Articulation uses a new note edit kind (one articulation for all targets).
- Q: Which policy decides reserved controllers? → A: The production export's existing policy function is the only authority (no copy of the list); numbers above 119 are out of range for lanes as for articulation controllers.
- Q: What is "event order honored" concretely? → A: (1) after every edit the track's controller list equals itself sorted canonically (tick, then program change, control change, pitch bend, channel pressure, poly pressure; stable); (2) the exported full-song file contains, per track, exactly the song's controller events in that order, and at equal ticks controller events precede note-ons. Both checked on random edit sequences.
- Q: Which track do lanes edit? → A: The roll's active track, which must be in the edit scope (focus or multi-track) and unlocked; otherwise refused with the scope reason.
- Q: How is articulation export compatibility demonstrated? → A: Building the production export with the built-in controller and keyswitch articulation maps after random articulation edits succeeds, and the reported articulation events / keyswitches equal an independent count of articulation changes between successive onsets per track.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Draw a controller curve (Priority: P1)

The musician chooses a lane (sustain, a controller number such as 1 modulation or 11 expression, pitch bend or channel
pressure) for the active track. Dragging across the lane draws a line of points on the grid between the press and
release positions, replacing the lane's existing points in that time span; a single click sets one point. Alt-drag
erases the points in the span. Each gesture is one undoable edit; nothing is written while dragging; Escape cancels.

**Why this priority**: Core of the feature.

**Independent Test**: For random drawn spans, the lane afterwards equals the previous lane outside the span plus the
drawn points inside it, every value is within the lane's range, and one edit is produced per gesture.

**Acceptance Scenarios**:

1. **Given** the CC 11 lane and a 1/16 grid, **When** the musician drags from beat 1 (value 20) to beat 2 (value 100), **Then** five points at 0, 120, 240, 360, 480 ticks with values 20, 40, 60, 80, 100 replace the CC 11 points in that span.
2. **Given** the sustain lane, **When** a line is drawn, **Then** only on (127) and off (0) values are written (threshold at 64) and consecutive equal values are not repeated.
3. **Given** the pitch-bend lane, **When** the line is drawn to the top, **Then** the value is 8191 (never more); the bottom is -8192.

---

### User Story 2 - Reserved controllers refused (Priority: P1)

The musician cannot choose or write a reserved controller (bank select 0/32, data entry 6/38, NRPN/RPN 96-101, channel
mode 120-127) or a number outside 0-119; the lane selector rejects it with a message naming the policy, and any edit
naming one is refused before the song changes.

**Why this priority**: Acceptance criterion "existing reserved controller policy honored".

**Independent Test**: For every controller number 0-127, a lane edit is accepted exactly when the production export
policy accepts the controller.

---

### User Story 3 - Event order and export compatibility (Priority: P1)

After any expression edit the track's controller events stay in the canonical order (by tick, then program change before
control change before pitch bend before pressure), and the production export of the song writes them unchanged and
before note-ons at the same tick; articulation edits are picked up by the export's articulation maps.

**Why this priority**: Acceptance criterion "event order honored" and "production export compatibility".

**Independent Test**: For random edit sequences, the song's controller order is canonical, the exported full-song file
contains exactly the song's controller events per track in that order with controllers before notes at equal ticks,
and the articulation events/keyswitches the export reports equal an independent count of articulation changes.

---

### User Story 4 - Articulation lane (Priority: P2)

With notes selected, the musician sets their articulation (normal, staccato, legato, accent, tenuto, marcato) with keys
1-6 in the articulation lane; the lane shows each note's articulation as a text marker (not only colour). One edit per
key press; locked notes refused.

### Edge Cases

- Locked or out-of-scope active track: lane edits refused (track_locked / no edit scope), nothing written.
- Drawing beyond the song's tick range: clamped to the valid range.
- Program-change events are never touched by lanes.
- A span with no change (redrawing identical points): no edit.
- Duplicate events at one tick in a lane: the drawn point replaces all of them inside the span.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lanes MUST be: sustain (controller 64, values 0/127), controller N (0-119, not reserved; values 0-127), pitch bend (-8192..8191), channel pressure (0-127), articulation (per note).
- **FR-002**: A drawn line MUST replace the lane's events in the half-open span [first tick, last tick + 1) of the line with points on the grid (one beat without snapping) linearly interpolated and rounded half away from zero; sustain thresholds at 64; consecutive equal values collapse; Alt-drag erases the span.
- **FR-003**: Controller numbers MUST follow the existing production export policy: reserved numbers (0, 6, 32, 38, 96-101, 120-127) and numbers outside 0-119 refused with pianoroll.controller_reserved / pianoroll.controller_out_of_range.
- **FR-004**: After every expression edit the track's controller events MUST be in canonical order and events of other lanes and program changes MUST be unchanged.
- **FR-005**: Expression edits MUST go through the roll's edit path as one undo step (one workspace version in workspace mode) with scope and track lock checked at apply.
- **FR-006**: The articulation lane MUST set the selected notes' articulation with keys 1-6 as one note edit; only articulation changes.
- **FR-007**: The production export MUST accept every song produced by expression edits and write the lanes' events unchanged, before note-ons at equal ticks.
- **FR-008**: Each lane MUST state its name, range and point count in text (accessible description); points and the articulation markers use shapes/text, not colour alone.

### Non-functional Requirements

- **NFR-001**: Lane model, drawing, validation and application MUST be Qt-free core logic.
- **NFR-002**: No network; no change to the song schema or the export format.
- **NFR-003**: Existing roll, velocity lane and export behaviour MUST be unchanged.

### Non-goals

- Poly pressure lanes, NRPN/RPN editing, curve shapes other than straight lines, automation of plugin parameters, per-note expression (MPE).

### Error states

- pianoroll.controller_reserved, pianoroll.controller_out_of_range, pianoroll.expression_value_out_of_range, pianoroll.expression_points_invalid, pianoroll.edit_noop, pianoroll.track_missing, pianoroll.out_of_scope, pianoroll.track_locked, pianoroll.scope_changed, pianoroll.note_locked (articulation).

### Data ownership

- Controller events and articulations belong to the song and change only through the edit sink; lane choice and drawing state are view state. Only the musician's gestures and keys change them.

### Key Entities

- **Expression lane**: kind (sustain, controller, pitch bend, channel pressure, articulation) and controller number.
- **Expression edit**: track, lane, tick span, replacement points.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all 128 controller numbers, acceptance matches the export policy exactly (0 mismatches).
- **SC-002**: Over at least 2,000 random expression edits, 100% leave canonical event order, other lanes untouched, values in range, and the export containing exactly the song's controller events in order.
- **SC-003**: 100% of articulation edits change only articulation; the export's articulation counts equal an independent count.
- **SC-004**: Every gesture or key press yields at most one undo step; undo restores the song byte-identically.

## Assumptions

- Conventions per sources in range S610..S619 (two for this feature).
- The target track is the roll's active track; lanes are companion widgets like the velocity lane, not wired into the main window.
