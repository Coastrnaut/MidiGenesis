# Feature Specification: MG-412 Ghost notes

**Feature Branch**: `worktree-agent-a3091436b3dde4677` (spec directory `412-mg-412-ghost-notes`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-412 Ghost notes: Dim nonactive layers optionally, maintain distinguishable overlaps. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Ghosts never hit-test editable in focus mode. Preserve existing functionality and approved Round 3 decisions."

**Context**: Builds on MG-411 (all visible tracks drawn, active track in front). "Ghost notes" are the notes of
visible non-active tracks (context layers). Focus mode as an editing workflow is MG-413; this feature fixes how ghosts
look and guarantees at the hit-test level that a ghost is never an editable target while focus applies.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Should ghosts be editable directly in any focus-mode variant (as one DAW offers with an "editable ghosts" option)? → A: No. In focus mode ghosts are never editable; editing other tracks requires switching the active track or the explicit multi-track mode (MG-414). The opposite choice is recorded as a rejected alternative.
- Q: How does the musician identify a ghost note without editing it? → A: An inspection hit test reports every visible candidate with its track and a context flag; the UI may show it as a tooltip/status text (MG-413 uses it to say "belongs to track N; make it active to edit").
- Q: Where does the dimming option live and is it saved? → A: In the render theme of the view (dim on/off and opacity); not saved by this feature, not in the song. A later view-preferences feature may persist it.
- Q: How is "distinguishable overlap" demonstrated? → A: Draw-list check that every ghost outline follows all ghost fills and precedes the active layer, plus an offscreen pixel check that the lower ghost's outline is painted inside the upper ghost's area, plus a composite check that the dimmed overlap colour differs from both single colours.
- Q: Does moving outlines into a separate pass change the draw command numbering? → A: Yes, a new layer value (ghost edges) is inserted after Ghost, shifting the numeric codes of later layers in the recorded log; no committed fixture depends on these codes (the MG-411 fixture uses letters), so this is recorded, not a migration.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ghosts can never be edited by accident (Priority: P1)

While editing the bass, the musician clicks on a chord note that is shown as context. Nothing about the chord changes:
the click can at most identify the ghost note ("belongs to track 4"), never select it for editing.

**Why this priority**: Acceptance criterion: ghosts never hit-test editable in focus mode.

**Independent Test**: For random songs, layer settings and every pixel of a view, focus-mode hit testing returns only
active-track notes as editable candidates; an inspection query that also reports ghost notes marks every ghost as
context and not editable.

**Acceptance Scenarios**:

1. **Given** focus mode and a pixel covered only by a ghost note, **When** hit testing for editing, **Then** nothing editable is hit.
2. **Given** focus mode and a pixel covered by an active note and a ghost note, **When** hit testing, **Then** the only candidate is the active note.
3. **Given** an inspection query at a ghost note, **When** hit testing for information, **Then** the ghost is reported with its track, marked context and not editable.
4. **Given** the active track is locked or not editable, **When** hit testing, **Then** its notes are reported not editable and ghosts are still not editable.

---

### User Story 2 - Optional dimming (Priority: P2)

The musician can switch ghost dimming on (default: context notes translucent, active notes solid) or off (context
notes in full colour) depending on how much context they want to see; in both settings context notes remain
recognisable as context without relying on colour (outline and bracketed label from MG-410).

**Why this priority**: Scope: "dim nonactive layers optionally".

**Independent Test**: Render with dimming on and off; ghost fill opacity follows the setting; the non-colour context
cues are identical in both; the active layer is unaffected.

**Acceptance Scenarios**:

1. **Given** dimming on, **When** drawn, **Then** ghost fills use the dim opacity and active fills are opaque.
2. **Given** dimming off, **When** drawn, **Then** ghost fills are opaque, and ghost notes still carry the context outline (and label where space allows).
3. **Given** a dim opacity set below the visibility floor, **When** drawn, **Then** the floor is used so ghosts never become invisible.

---

### User Story 3 - Overlapping ghosts stay distinguishable (Priority: P1)

Where context notes of two tracks overlap, the musician can still see both: each ghost keeps its own outline on top
of all ghost fills, and with dimming on the overlap area is visibly different from either note alone.

**Why this priority**: Scope: "maintain distinguishable overlaps".

**Independent Test**: For overlapping ghost notes of different tracks, the outline of the lower ghost is still painted
across the upper ghost's area, and with dimming on the overlap colour differs from both single-ghost colours.

**Acceptance Scenarios**:

1. **Given** two overlapping ghost notes, **When** drawn, **Then** both outlines are drawn after all ghost fills (in layer order), so neither outline is covered by the other ghost's fill.
2. **Given** dimming on and two overlapping ghosts with different colours, **When** drawn, **Then** the overlap colour differs from each ghost's single colour.

### Edge Cases

- No active track: every visible track is drawn as ghost; focus-mode editing hits nothing.
- Hidden ghost layers: never hit, never drawn (MG-411).
- Locked ghost notes: dashed outline (MG-410) in the ghost outline pass; never editable.
- Dimming setting changed while a view is open: next drawing uses it; nothing persisted in the song.
- Same-colour ghost tracks: outlines still separate the notes; identity via label/pattern (MG-410).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In focus mode, hit testing for editing MUST return candidates only from the active layer; ghost notes MUST never be editable candidates.
- **FR-002**: An inspection hit test MUST report notes of all visible layers (active first, then context front to back) with track, part and a context flag; every context candidate MUST be not editable.
- **FR-003**: Active candidates are editable only when the active layer is editable and the note (or its track) is not locked.
- **FR-004**: Ghost dimming MUST be a view option (on by default) with an opacity; when off, ghost fills are opaque.
- **FR-005**: Ghost opacity MUST never fall below a visibility floor (48 of 255).
- **FR-006**: Ghost outlines MUST be drawn after all ghost fills, in layer order, and before the active layer.
- **FR-007**: Non-colour context cues (outline, bracketed label) MUST be the same with dimming on or off.
- **FR-008**: Existing behaviour is preserved: MG-407..MG-411 checks keep passing; the active layer drawing and identity fixture are unchanged; the old single-track roll is unchanged.

### Non-functional Requirements

- **NFR-001**: Qt-free core; no new persisted data; batching stays bounded (outline pass batched per track run).
- **NFR-002**: Deterministic output.

### Non-goals

- Gesture handling and the focus/multi-track mode switch (MG-413, MG-414); overlap pick list (MG-415); persisting the dimming preference (view preferences arrive with the studio shell).
- Keyboard interaction: none added here; keyboard paths for editing arrive with MG-413..MG-415.
- Network and files: drawing and hit testing read the in-memory snapshot only; no network access, no file writes,
  no song revision (core library rule).

### Error states

- None new: out-of-range opacity is clamped, not an error.

### Data ownership

- Song owns notes; layer model owns active/visible/editable; the render theme owns the dimming option for the view.

### Key Entities

- **Ghost options**: dim on/off, opacity (clamped to the floor).
- **Hit candidate**: note, track, part, editable, context.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over at least 6 random songs and every 2nd pixel of each view, 0 context candidates are editable in focus or inspection hit tests, and focus hit tests return 0 context candidates.
- **SC-002**: With dimming off, 100% of ghost fills are opaque; with dimming on, 100% use the configured (or floor) opacity.
- **SC-003**: For every pair of overlapping ghost notes in the fixture, both outlines are painted after both fills (rendered pixel check on the lower ghost's outline inside the upper ghost's area).

## Assumptions

- "Focus mode" = editing restricted to the active layer (MG-409 rule; MG-413 builds the workflow). Inspection is the way to identify a ghost (S500: other DAWs switch to the owning channel through a dedicated gesture).
- Visibility floor 48/255 chosen so dimmed ghosts stay visible on light and dark canvases; reversible constant.
- Sources: S500 (FL Studio ghost notes), S426 (Ableton focus mode).
