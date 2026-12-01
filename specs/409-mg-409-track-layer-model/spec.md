# Feature Specification: MG-409 Track layer model

**Feature Branch**: `worktree-agent-a7a892f10ec719927` (spec directory `409-mg-409-track-layer-model`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-409 Track layer model: Store visible/editable/active track IDs, color and ordering independent of score mutation. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Stable IDs survive rename/reorder/reopen; visibility not mute. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-407/MG-408 ahead of the studio shell phase (MG-392..MG-406); a pure model
with no shell dependency. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Do layer changes create song revisions or undo steps? → A: No. Layer changes are view preferences; they never produce a song revision, are never part of the score's undo history and never block on score locks. (A view-preference undo is a later UX feature.)
- Q: When the song references a track the document does not know, or the document references a missing track, what happens? → A: Reconcile keeps known settings, appends unknown song tracks (visible, editable) at the end, and drops document entries for missing tracks; the result is deterministic for the same inputs.
- Q: Can a locked track be the active layer? → A: Yes. Lock is a score property; the layer can be active and visible, and MG-407 hit testing reports its notes as not editable. The layer "editable" flag is a separate view choice and does not lock the score.
- Q: How is "reopen" demonstrated without the future workspace database? → A: Save the song with the existing project save/load and the layer document as a separate JSON file in a temporary folder; reload both and reconcile; all settings must match. The workspace view-preferences table (MG-317+) will store the same document.
- Q: What does loading a bad document do? → A: Refuse with a typed error (`pianoroll.layers_malformed`, `pianoroll.layers_version`); the caller keeps defaults derived from the song; unknown extra fields are ignored for forward compatibility within the same major version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose which tracks to see and which one to edit (Priority: P1)

A musician shows the bass and drums as context while editing the melody. They hide the strings, mark the drums as
not editable (visible as a guide only) and make the melody the active track. The roll draws the visible tracks,
edits only the active one, and nothing about the song itself changes.

**Why this priority**: Active-track editing with ghosted context layers is the core of the layered roll.

**Independent Test**: Toggle visibility, editability and the active track on a fixture song and check the render
order handed to the roll, and that the song is byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** a song with four tracks, **When** the user hides one track, **Then** that layer is not drawn or hit, and the song is unchanged.
2. **Given** a track made active, **When** the render order is produced, **Then** that track is the active layer (in front) and only it is editable by default.
3. **Given** the active track is hidden, **When** visibility changes, **Then** the next visible, editable track in display order becomes active (or none), never a hidden one.
4. **Given** the user tries to make a hidden or unknown track active, **When** requested, **Then** it is refused with a reason and nothing changes.

---

### User Story 2 - Hiding is not muting (Priority: P1)

The musician hides a track to unclutter the roll but still hears it; they mute another track but still see it.

**Why this priority**: Acceptance: visibility is not mute (Round 3 decision: visibility independent of mute/solo and lock).

**Independent Test**: Hide a track and check its mute/solo/lock flags are unchanged; mute a track in the song and
check it stays visible in the layer model.

**Acceptance Scenarios**:

1. **Given** a visible, unmuted track, **When** it is hidden, **Then** its mute, solo and lock state in the song are unchanged.
2. **Given** a muted track, **When** the layer model reconciles with the song, **Then** the track remains visible.

---

### User Story 3 - Settings follow the track, not its name or position (Priority: P1)

The musician renames tracks, reorders them in the song and closes and reopens the project; each track keeps its
visibility, editability, display position, colour choice and active state, because everything is keyed by the
track's stable ID.

**Why this priority**: Acceptance: stable IDs survive rename, reorder and reopen.

**Independent Test**: Configure layers, rename and reorder the song's tracks, save the song and the layer document,
reload both and reconcile; every layer setting is identical.

**Acceptance Scenarios**:

1. **Given** configured layers, **When** a track is renamed, **Then** its layer settings are unchanged.
2. **Given** configured layers, **When** the song's track order changes, **Then** the layer display order is unchanged.
3. **Given** saved song and layer document, **When** both are reopened, **Then** all layer settings including the active track are identical.
4. **Given** a track added to the song, **When** reconciled, **Then** it appears at the end of the display order, visible and editable; a removed track's settings are dropped.

---

### User Story 4 - Reorder layers and pick a colour (Priority: P2)

The musician drags a track up in the track list (display order) and picks a custom colour for it; the choice is a
view preference, not a change to the music.

**Why this priority**: Ordering and colour are part of the layer model; colour accessibility is MG-410.

**Independent Test**: Move a layer to every position and set/clear a colour override; order and colour round-trip
through the saved document; invalid colours are refused.

**Acceptance Scenarios**:

1. **Given** four layers, **When** one is moved to position 0, **Then** the display order changes and every other layer keeps its relative order.
2. **Given** a colour override "#RRGGBB", **When** saved and reopened, **Then** it is restored; a malformed value is refused.

---

### Edge Cases

- Empty song: empty layer model, no active track.
- Duplicate track IDs in the song: reconcile refuses with a typed error and keeps the previous model.
- Saved document from a newer schema version, malformed JSON, unknown fields: refused (newer/malformed) or ignored (unknown fields) with a typed error; the caller falls back to defaults derived from the song.
- Saved document naming tracks that no longer exist: those entries are dropped at reconcile.
- All tracks hidden: no active track; the roll draws nothing but the grid.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST keep, per stable track ID: visible, editable, display position, optional colour override; plus one active track ID (or none).
- **FR-002**: The layer model MUST be separate from the song: changing it MUST NOT change the song or its serialized form, and it MUST NOT read or write mute, solo or lock.
- **FR-003**: Hidden layers MUST NOT be drawn or hit; non-editable visible layers MUST be drawn as context only; the active layer MUST be drawn in front.
- **FR-004**: Making a hidden or unknown track active MUST be refused with a typed error; hiding the active track MUST move the active selection to the next visible editable layer in display order (wrapping), or none.
- **FR-005**: Reconciling with a song snapshot MUST keep settings for existing IDs, append new IDs (visible, editable) at the end of the display order, and drop IDs no longer present.
- **FR-006**: Moving a layer MUST change only display order; positions outside the list MUST be clamped.
- **FR-007**: Colour overrides MUST be "#RRGGBB" strings or absent; malformed values MUST be refused.
- **FR-008**: The model MUST serialize to a versioned view-preferences document and load it back exactly; newer versions and malformed documents MUST be refused with typed errors.
- **FR-009**: The model MUST produce the render order consumed by the MG-407 scene, draw list and hit testing.
- **FR-010**: The model MUST be Qt-free and build in the core-only configuration.
- **FR-011**: Layer changes MUST NOT create song revisions or score undo steps and MUST NOT be blocked by score locks; a locked track may be active (its notes remain non-editable in hit testing).

### Key Entities

- **Track layer**: track ID, visible, editable, colour override (optional).
- **Track layer model**: ordered layers (display order, top of the track list first), active track ID, schema version.
- **View-preferences document**: versioned JSON of the model, stored apart from the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After any sequence of layer operations (at least 1,000 random operations), the song's serialized form is byte-identical to the original.
- **SC-002**: After rename, reorder and save/reopen of a song with at least 8 tracks, 100% of layer settings are identical.
- **SC-003**: Hiding never changes mute/solo/lock; muting never changes visibility, in 100% of cases.
- **SC-004**: 100% of refusal cases (hidden/unknown active, malformed colour, newer/malformed document, duplicate IDs) return the expected error and leave the model unchanged.
- **SC-005**: The core-only configuration builds and runs the layer model tests.

## Assumptions

- Display order equals track-list order top to bottom; the roll draws the list's last layer front-most among non-active layers, and the active layer in front of all (consistent with MG-407).
- Persistence of the document in the workspace view-preferences table is part of the workspace features (MG-317+); until then the document is a JSON value the caller stores next to the project. It is never stored in the song's metadata (that would be a score mutation).
- Accessibility of custom colours (contrast against the canvas) is enforced in MG-410; MG-409 only validates the format.
- No UI is added here: the track-list controls (show/hide, editable, active, colour) and their keyboard and screen-reader access arrive with the studio shell and accessibility features (MG-392..MG-406, MG-527..MG-541), which call this model. The document holds only IDs, flags and colours (no names, paths or user text).
- Source S426 (Ableton Live 12 manual, multi-clip editing and focus mode).
