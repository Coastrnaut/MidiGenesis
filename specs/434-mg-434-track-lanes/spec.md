# Feature Specification: MG-434 Track lanes

**Feature Branch**: `worktree-agent-ad5b164d6783183bb` (spec directory `434-mg-434-track-lanes`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-434 Track lanes: Display colored note-density/clip thumbnails and mute/solo/lock state. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Colors match piano roll; lane selection synchronized. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-432/MG-433 ahead of MG-411..MG-431; consumes the merged MG-409 track layer
model and MG-410 token palette. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How is "colours match the piano roll" proven rather than asserted? → A: The lane style calls the MG-410 `trackStyle` function with the same palette, theme and the track's layer entry; the test compares the lane colour with `makeRenderTheme(...).trackColor(id)` (the function the piano roll's draw list uses) and the lane pattern with the roll's note style for every case in SC-001, including a custom colour that fails contrast.
- Q: Where does the shared selection live and who may change it? → A: A Qt-free `SharedSelection` object (one per studio window) holds selected track IDs and the active track; any view may request changes through it; listeners are called synchronously once per effective change with a monotonically increasing serial; a no-op request does not notify. It is view state: never persisted, never part of the song or undo history.
- Q: What happens when the shared active track cannot become the roll's active layer? → A: The synchronizer returns the layer model's typed error (`pianoroll.layer_hidden`, `pianoroll.unknown_track`), leaves the layer model unchanged and the shared selection as chosen; the view shows the reason in its status text. No silent override of a hidden layer.
- Q: What is a density column's tick span? → A: The MG-408 pixel span `[firstTickAtX(x), firstTickAtX(x + 1))`; a note counts when it overlaps the span (start < span end and end > span begin). Empty spans (zoomed in below one tick per pixel) count notes covering that tick boundary via the same rule applied to `[t, t + 1)` where t is the column's tick.
- Q: Does selecting a lane change visibility or mute? → A: No. Selection changes only the shared selection and, through the synchronizer, the roll's active layer; visibility, editability, mute, solo and lock are untouched.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where each track plays (Priority: P1)

Below the section markers the musician sees one lane per track. Each lane shows the track's clips (its notes grouped
by section) in the same colour the piano roll uses for that track, with a small density thumbnail showing where the
notes are busy or sparse, so they can spot an empty chorus bass or a crowded drop at a glance.

**Why this priority**: The lanes are the arrangement overview of every part.

**Independent Test**: Build lane thumbnails for fixtures and compare per-column note counts with a brute-force count;
compare every lane colour with the piano roll's colour for the same track in each theme, with and without custom
colours.

**Acceptance Scenarios**:

1. **Given** a track with notes in three sections, **When** lanes are drawn, **Then** three clip blocks appear in the lane at the exact section-bounded positions.
2. **Given** any track ID, theme (light, dark, high contrast) and optional custom colour, **When** lanes are drawn, **Then** the lane colour and pattern equal the piano roll's colour and pattern for that track.
3. **Given** a lane at any zoom, **When** the density thumbnail is computed, **Then** each column's value equals the number of the track's notes sounding in that column's tick span.
4. **Given** tracks reordered or renamed in the song, **Then** each track keeps its colour (colour follows the stable track ID).

---

### User Story 2 - Read mute, solo and lock at a glance (Priority: P1)

Each lane header shows the track name and text badges for muted (M), solo (S) and locked (L), plus a note when the
track is silenced because another track is soloed. None of this depends on colour alone.

**Why this priority**: Round 3 requires visible mute/solo/lock state that is independent of visibility and readable
without colour.

**Independent Test**: For every combination of mute/solo/lock and "another track soloed", the badges and description
text match a truth table.

**Acceptance Scenarios**:

1. **Given** a muted, locked track, **Then** its header shows "M" and "L" and its description says "muted, locked".
2. **Given** another track is soloed and this one is not, **Then** this lane's description says "silent (another track is soloed)".
3. **Given** a hidden layer in the piano roll, **Then** the lane still shows the track (visibility is a roll view preference, not a song state).

---

### User Story 3 - Selecting a lane selects the track everywhere (Priority: P1)

Clicking a lane header (or moving with Up/Down) makes that track the selected, active track; the piano roll's active
layer follows, and selecting a track elsewhere highlights its lane. There is one shared selection, not two.

**Why this priority**: Acceptance - lane selection synchronized.

**Independent Test**: Drive the shared selection from the lane hit test and from outside; check the lane highlight,
the layer model's active track and listener notifications stay equal.

**Acceptance Scenarios**:

1. **Given** the timeline and a piano-roll layer model, **When** the user clicks lane 2, **Then** the shared selection's active track is lane 2's track and the layer model's active layer is the same track.
2. **Given** the active track is changed outside the timeline, **Then** the timeline highlights that lane.
3. **Given** the user selects a lane whose roll layer is hidden, **Then** the shared selection still selects the track, the layer model refuses (hidden layers cannot be active) and the refusal is reported, not hidden.
4. **Given** the selected track is removed from the song, **Then** the selection drops it and listeners are notified once.

### Edge Cases

- No tracks: no lanes; the lane area says "No tracks".
- Track with no notes: lane present, no clips, empty thumbnail.
- Very dense lane (thousands of notes per column): counts stay exact; display scales to the lane maximum.
- Custom colour rejected for contrast in the piano roll: the lane uses the same fallback palette colour.
- Lane taller than the widget: lanes below the visible height are not drawn but remain keyboard-selectable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each track MUST have a lane with clip blocks at the exact MG-432 clip region bounds, drawn with the track's colour and pattern.
- **FR-002**: Lane colour, pattern and label MUST be computed by the same function the piano roll uses for the same track ID, theme and layer settings (custom colours included).
- **FR-003**: The density thumbnail MUST give, per pixel column of the visible canvas, the exact count of the track's valid notes overlapping that column's tick span, plus the lane maximum.
- **FR-004**: Lane headers MUST show the name and text badges M/S/L, and a description that includes muted, solo, locked and "silent (another track is soloed)" where applicable.
- **FR-005**: A single shared selection model MUST hold the selected tracks and the active track, notify listeners once per change, and be the only selection state used by the timeline.
- **FR-006**: A synchronizer MUST apply the shared active track to the piano-roll layer model and report refusals (hidden or unknown layer) without changing either model further.
- **FR-007**: Lane hit testing MUST map pointer y to a lane (header or canvas) consistently with drawing; Up/Down MUST move the active lane.
- **FR-008**: The timeline MUST NOT change mute, solo, lock or any song data; it only displays them.
- **FR-009**: When the song changes, selection entries for removed tracks MUST be dropped.

### Key Entities

- **Lane style**: track ID, colour, pattern, label, custom/rejected flags (identical to the piano-roll track style).
- **Density strip**: per-column counts and maximum for one lane and viewport.
- **Lane cues**: badges text and description.
- **Shared selection**: selected track IDs, active track ID, change serial, listeners.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every track ID 1..60 x 3 themes x (no custom, accepted custom, rejected custom), lane colour and pattern equal the piano-roll style in 100% of cases.
- **SC-002**: Density counts equal a brute-force count for 100% of columns on fixed and at least 100 randomized lanes at several zoom levels.
- **SC-003**: All 16 mute/solo/lock/other-solo combinations produce the expected badges and description.
- **SC-004**: After any sequence of at least 500 random selection operations, the lane highlight, shared selection and layer-model active track agree whenever the layer is visible, and every refusal is reported.
- **SC-005**: The timeline never changes the song (byte-identical) in 100% of tested interactions; core tests run in the core-only build.

## Assumptions

- Mute/solo/lock toggles are not added here (display only); toggling goes through the existing track panel and document edit path, and a later timeline command can call the same path.
- The shared selection model is a view-state object owned by the studio (one instance) and passed to views; it is not persisted and holds no music.
- Thumbnails count sounding notes per column (overlap), not note starts, so long pads read as continuous.
- Research: S510 (Ableton Arrangement View: clips in track lanes), S427 (WCAG 2.2 Use of Color: text badges besides colour).
