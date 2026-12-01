# Feature Specification: MG-435 Section range selection

**Feature Branch**: `worktree-agent-ad5b164d6783183bb` (spec directory `435-mg-435-section-range-selection`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-435 Section range selection: Select bars and regions for editing or AI instructions. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Selection maps to exact ticks and IDs; visible scope. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built with MG-432..MG-434 ahead of MG-411..MG-431. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: Which bar does a lane click select when the click lands mid-bar? → A: The bar containing the column's first tick (`tickToBar(firstTickAtX(x))`); shift-click extends from the anchor bar to the clicked bar inclusive in either direction (`[min, max + 1)`).
- Q: What does the exported scope document look like? → A: JSON `{"kind": "mg.timelineScope", "version": 1, "fingerprint", "ticks": {"begin", "end"}, "bars": {"first", "last"} (1-based inclusive), "barAligned", "tracks": [...], "notes": [...], "sections": [...], "heldOver", "locked"}` serialized with the core canonical JSON writer; no names, paths or provider data (IDs and counts only).
- Q: When is a scope stale and what does remap do? → A: Stale iff the song fingerprint differs (`timeline.selection_stale`); remap rebuilds the scope with the same ticks and the surviving subset of track IDs on the new snapshot (unknown tracks dropped, and if all are gone the scope is refused with `timeline.unknown_track`).
- Q: How are tick ranges that do not fall on bar lines handled? → A: Allowed (`selectTicks`); `barAligned` is false and the displayed bars are the bars touched (first = bar of begin, last = bar of end - 1).
- Q: Does the scope respect locks? → A: It reports the locked-note count (note or track lock) and never filters locked notes out, so the user sees exactly what an edit would touch; refusing edits to locked material remains the edit path's job.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Select a section or bars as an exact scope (Priority: P1)

The musician clicks the "build" marker, or clicks bar 9 in the bass lane and shift-clicks bar 16, and sees the
selected range highlighted with a readable scope: "Bars 9-16 (build 'Rise'), 1 track, 143 notes (4 locked)". The
selection is exact: the same ticks and note IDs a later edit or AI instruction will use.

**Why this priority**: Acceptance - selection maps to exact ticks and IDs; visible scope.

**Independent Test**: For fixtures with variable meters, select bar ranges, sections and tick ranges; compare begin/
end ticks, bar numbers, track IDs, note IDs, locked and held-over counts with a brute-force oracle.

**Acceptance Scenarios**:

1. **Given** a song with a meter change, **When** bars 9-16 are selected, **Then** the scope's begin and end equal the exact bar-start ticks and the note IDs are exactly the scoped tracks' notes starting inside the range.
2. **Given** a click on a section marker, **When** the scope is built, **Then** it equals that section's exact region across all tracks, and lists the section key.
3. **Given** a lane click on bar 9 and a shift-click on bar 16 of the same lane, **Then** the scope is bars 9-16 for that track only.
4. **Given** notes that start before the range and sound into it, **Then** they are not in the note IDs but are counted and shown as "held over" so nothing is silently cut off.

---

### User Story 2 - Use the scope for an edit or an AI instruction (Priority: P1)

The musician's selection is handed to an edit command or an AI instruction as a self-describing scope (ticks, bars,
track IDs, note IDs, section keys, song fingerprint). If the song changes before it is used, the scope is reported
stale instead of being applied to the wrong notes.

**Why this priority**: The scope is only safe if it is exact and verifiable against the current song.

**Independent Test**: Serialize scopes, validate them against the same and an edited song, and re-derive (remap)
after edits.

**Acceptance Scenarios**:

1. **Given** a scope, **When** it is exported for an instruction, **Then** the document lists ticks, 1-based bars, track IDs, note IDs, section keys, counts and the fingerprint, deterministically.
2. **Given** the song was edited after selection, **When** the scope is validated, **Then** it is refused as stale with a reason; a remap re-derives the IDs for the same ticks and tracks from the new song and drops removed tracks.
3. **Given** a scope that includes locked notes, **Then** the scope says how many are locked so the user knows an edit may be refused.

---

### User Story 3 - Select without dragging (Priority: P2)

Every range can be made by click, shift-click and keyboard: Shift+Left/Right extend by one bar, Escape clears.

**Why this priority**: Single-pointer and keyboard operation (WCAG 2.2 SC 2.5.7).

**Independent Test**: The same ranges are produced by click/shift-click and by keyboard in the view test.

**Acceptance Scenarios**:

1. **Given** a bar selected, **When** Shift+Right is pressed twice, **Then** the scope covers three bars.
2. **Given** a selection, **When** Escape is pressed, **Then** the range is cleared and listeners are notified once.

### Edge Cases

- Empty range (end <= begin), negative ticks, bar numbers past the supported range: refused with typed errors.
- Unknown track ID or section index: refused with typed errors.
- Range beyond the last note or section: allowed (empty note list), with the scope saying "0 notes".
- A scope request with an empty track list covers all tracks (core default, used by section/marker scopes); the view's lane ranges always pass the lane's track or the selected tracks.
- A timeline not built from the given song: refused (`timeline.timeline_stale`) so IDs never mix snapshots.
- Scope over 100,000 notes: note IDs listed in full (sorted); the visible text shows counts only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A range scope MUST hold begin/end ticks, first/end bar (0-based, half-open; displayed 1-based inclusive), whether it is bar-aligned, scoped track IDs (sorted), note IDs (sorted), held-over count, locked count, overlapping section keys and the song fingerprint.
- **FR-002**: Bar ranges MUST map to the exact bar-start ticks of the song's meter map; section ranges to the section's exact region.
- **FR-003**: Note membership MUST be: valid note on a scoped track whose start lies in [begin, end); notes starting before begin and ending after begin MUST be counted as held over.
- **FR-004**: Invalid input MUST be refused with typed errors (empty range, out of range, unknown track, unknown section).
- **FR-005**: A scope MUST be validated against a song (stale when the fingerprint differs) and re-derivable (remap) on a new snapshot, dropping tracks that no longer exist.
- **FR-006**: A scope MUST export to a deterministic, versioned document for edits and AI instructions; it MUST contain no user paths, credentials or provider data.
- **FR-007**: The shared selection MUST hold at most one range scope; setting an equal scope MUST NOT notify; clearing MUST notify once.
- **FR-008**: The timeline MUST show the scope visibly: a highlighted band over the range on the scoped lanes and marker row, and a scope text (bars, section names, track and note counts, locked and held-over counts), also exposed as accessible text.
- **FR-009**: The view MUST support marker click (section scope, all tracks), lane click (bar scope, that track), shift-click (extend), Shift+Left/Right (extend by a bar) and Escape (clear).
- **FR-010**: Selecting a range MUST NOT change the song.

### Key Entities

- **Range scope**: as FR-001.
- **Scope document**: versioned export of a range scope (kind "mg.timelineScope").

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On fixed and at least 200 randomized songs, 100% of scopes (bar, section, tick ranges; random track subsets) equal a brute-force oracle in ticks, bars, note IDs, held-over and locked counts and section keys.
- **SC-002**: 100% of refusal cases return the expected typed error.
- **SC-003**: After any tested edit, 100% of old scopes are reported stale and remap equals a fresh selection of the same range.
- **SC-004**: The exported document is byte-identical across repeated exports and contains every listed field.
- **SC-005**: Click, shift-click and keyboard produce identical scopes for the same bars in the view test; the song is unchanged; core tests run in the core-only build.

## Assumptions

- The scope is selection state, not persisted; persisting scopes with AI tasks belongs to the orchestration features (task read/write footprints), which can store the exported document.
- Edit commands that consume the scope are later features; this feature guarantees the scope is exact and verifiable.
- Section ranges cover all tracks; lane ranges cover the lane's track (or the shared selection's tracks when several are selected).
- Research: S510 (Ableton 6.9 selecting time; 6.2 zoom to selection), S513 (WCAG 2.2 SC 2.5.7 Dragging Movements).
