# Feature Specification: MG-411 Multi-track renderer

**Feature Branch**: `worktree-agent-a3091436b3dde4677` (spec directory `411-mg-411-multi-track-renderer`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-411 Multi-track renderer: Render all visible tracks together with active track foreground. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Pixel/scene fixture shows expected layers and note identity. Preserve existing functionality and approved Round 3 decisions."

**Context**: Builds on the merged MG-407..MG-410 layered roll model (scene, viewport, draw list, track layer model,
token palette). The new roll view stays out of the main window's default layout; the existing single-track roll is
unchanged.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What is the stacking order of context tracks, given the layer list is shown top to bottom? → A: The MG-409/MG-407 contract: layer order is back to front (first entry drawn first, at the back); the active layer is always drawn last. Reversible (one comparison in the draw-list builder).
- Q: How is "note identity" demonstrated without changing the existing draw command format? → A: Identity is derived from the draw list's note rectangles (each carries its note ID) plus the scene's note-to-track mapping; the draw command log of MG-407 stays unchanged, so existing fixtures are preserved.
- Q: What exactly is the committed fixture? → A: Two fixtures: (1) a canonical text listing of drawn notes (paint order, layer, track, note, rectangle) for a fixed 4-track song and view, committed under tests/fixtures/pianoroll and compared byte for byte by the Qt-free test; (2) an offscreen pixel check in the raster test that samples the centre of every drawn note's visible exclusive area and every overlap and compares with the expected composited colour.
- Q: When two context tracks share a style, may their batches still be merged for speed? → A: Only within one track's run; a new track starts a new batch run, so stacking follows layer order (a correctness fix of the MG-407 batching rule; the per-(layer, kind, style) uniqueness still holds within each track's run and for the existing fixtures).
- Q: Does applying the layer model to the view persist anything? → A: No. The view copies the render order; persistence of the layer model remains MG-409's own document, saved elsewhere.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See every visible track at once, active track in front (Priority: P1)

A musician working on the bass line sees the notes of drums, chords and melody in the same roll, each in its track
colour, while the bass notes are drawn in front of everything else so they are never hidden by context notes.

**Why this priority**: This is the core of the layered roll (autocreator section 4: "multiple colored MIDI tracks
simultaneously, active track foreground").

**Independent Test**: Render a fixture song with several tracks whose notes overlap; every note of every visible
track is drawn exactly once; at each pixel where an active note overlaps a context note the active note's colour is
shown; hidden tracks contribute nothing.

**Acceptance Scenarios**:

1. **Given** four tracks, three visible and one hidden, **When** the roll is drawn, **Then** every note of the three visible tracks inside the view is drawn once and no note of the hidden track is drawn.
2. **Given** an active-track note and a context note covering the same pixels, **When** the roll is drawn, **Then** the active note is drawn after (in front of) the context note and its colour is the pixel colour.
3. **Given** several context tracks overlapping each other, **When** the roll is drawn, **Then** they are stacked in the layer display order (front-most track last), independent of whether two tracks happen to share a colour or style.

---

### User Story 2 - Know which note belongs to which track (Priority: P1)

The musician (and every test and later feature: hit testing, accessible note list, proposals) can ask, for any drawn
note, which note ID and track ID it is, which layer (active or context) it was drawn in and in what paint order; and
for any pixel, which note is front-most there.

**Why this priority**: Acceptance requires a fixture showing expected layers and note identity; what is drawn must be
what is hit.

**Independent Test**: A canonical text fixture of the drawn notes (layer, track, note, rectangle, paint order) for a
fixed song and view equals a committed expected file; the front-most note reported for sampled pixels equals the
note found by hit testing all visible layers and matches the rendered pixel colour.

**Acceptance Scenarios**:

1. **Given** the fixture song and view, **When** the drawn-note fixture is produced, **Then** it equals the committed expected fixture byte for byte.
2. **Given** a pixel covered by notes of two tracks, **When** the front-most drawn note is requested, **Then** it is the active track's note if one covers the pixel, else the context note of the front-most layer.
3. **Given** the same song, layers, view and theme, **When** the roll is drawn twice, **Then** both results are identical (deterministic).

---

### User Story 3 - The layer settings drive the view (Priority: P2)

When the musician hides a track, changes the active track or reorders tracks in the track layer settings (MG-409), the
roll view follows immediately without touching the song.

**Why this priority**: The layer model exists; the view must consume it, not keep a second copy of the settings.

**Independent Test**: Apply a layer model to the roll view; the view's layer order equals the model's render order
and the drawn notes change accordingly; the song is unchanged.

**Acceptance Scenarios**:

1. **Given** a layer model with track B active and track C hidden, **When** it is applied to the view, **Then** B is drawn in front and C is not drawn.
2. **Given** a layer model applied to the view, **When** the view is drawn, **Then** no song data changes.

### Edge Cases

- No visible track, or the active track hidden: only background and grid are drawn for that layer; no error.
- Layer entries for track IDs missing from the scene are ignored; scene tracks absent from the layer order are not drawn.
- Two tracks with identical colour and style (custom duplicate, or palette repeat): stacking still follows layer order.
- Notes of one track overlapping each other: drawn in the scene's order (later on top) within that track.
- Notes partly outside the view: clipped as in MG-407; identity still reported for the drawn part.
- Empty song: no note identities; deterministic output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST draw the notes of every visible track in one view: context (non-active) tracks first, in layer display order back to front, then the active track in front.
- **FR-002**: Stacking MUST follow layer order regardless of colour or style equality between tracks; within a track, notes keep the scene order (later on top).
- **FR-003**: Hidden tracks and tracks absent from the layer order MUST NOT be drawn.
- **FR-004**: The system MUST report, for a drawn roll, every drawn note with note ID, track ID, layer (active or context), drawn rectangle and paint order.
- **FR-005**: The system MUST report the front-most drawn note at a pixel; this MUST agree with hit testing over all visible layers (active layer first) for every sampled pixel.
- **FR-006**: The system MUST produce a canonical, deterministic text form of the drawn notes, usable as a committed scene fixture.
- **FR-007**: A rendered image of the fixture MUST show, at sampled pixels, the colour of the front-most drawn note (active colour where an active note covers, the dimmed context colour where only context notes cover, the background elsewhere).
- **FR-008**: The roll view MUST accept the track layer model (MG-409) and the token palette theme (MG-410) as its inputs; applying them never modifies the song.
- **FR-009**: Existing behaviour MUST be preserved: the MG-407..MG-410 checks keep passing, the old single-track roll is unchanged and the new view is not added to the main window's default layout.

### Non-functional Requirements

- **NFR-001**: The multi-track model stays in the Qt-free core; the raster view only executes the result.
- **NFR-002**: Batching stays bounded: at most one batch per (layer, kind, style) within each track's run, so the command count does not grow with the number of notes.
- **NFR-003**: Drawing is a pure function of song snapshot, layer order, view and theme; no network, no file writes, no song revision.

### Non-goals

- Ghost dimming options and overlap outlines (MG-412), editing and hit-test policy for edits (MG-413..MG-415), velocity lanes, proposals overlays, main-window integration, accelerated backend, performance budgets (MG-542+).
- Keyboard interaction: this feature adds no input handling; keyboard paths arrive with editing (MG-413..MG-415) and
  the accessible note list (MG-527+), which can consume the drawn-note identity data defined here.

### Error states

- No error is raised for missing or hidden layers (they are simply not drawn). Scene build errors remain those of MG-407.

### Data ownership

- The song (Composition) owns notes and tracks; the layer model (MG-409) owns visibility, editability, order and active track; the renderer owns nothing persistent. The drawn-note fixture is a test artefact.

### Key Entities

- **Drawn note**: note ID, track ID, layer (active/context), rectangle in view pixels, paint order.
- **Layer order**: tracks back to front with visibility and the active track (from the layer model).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the fixture song, 100% of visible notes inside the view are drawn exactly once and 0 hidden-track notes are drawn.
- **SC-002**: The drawn-note fixture matches the committed expected fixture exactly, on every run.
- **SC-003**: At 100% of sampled pixels the front-most drawn note equals the hit-tested front-most note and the pixel colour equals the expected colour for that note's layer.
- **SC-004**: With two context tracks forced to the same colour, stacking order still equals layer order at every overlap pixel.

## Assumptions

- "Active track foreground" uses the MG-409 rule: the active layer is drawn in front of all others; context layers are drawn back to front in layer display order (first entry at the back).
- Context notes use the existing MG-407/MG-410 dimming (fixed alpha); configurable dimming is MG-412.
- The pixel fixture uses offscreen rendering; no screenshot of the running application is claimed.
- Sources: S501 (Logic Pro multi-region Piano Roll) and S426 (Ableton multi-clip editing) inform the layer behaviour; paraphrased design input only.
