# Feature Specification: MG-432 Timeline hierarchy

**Feature Branch**: `worktree-agent-ad5b164d6783183bb` (spec directory `432-mg-432-timeline-hierarchy`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-432 Timeline hierarchy: Represent section/track/clip lanes derived from canonical score and plan. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No duplicated editable timeline authority. Preserve existing functionality and approved Round 3 decisions."

**Divergence (recorded)**: built ahead of MG-411..MG-431 (the remaining piano-roll features) because it consumes only
the merged MG-407..MG-410 contracts (integer viewport, meter-aware grid, track layer model, token palette); another
agent owns MG-411..MG-415. The lead records this divergence.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: How is the hierarchy kept consistent with the song - incrementally updated or rebuilt? → A: Rebuilt from the current song snapshot after every song change (a pure function of the snapshot). There is no incremental update API, so it can never drift into a second authority; MG-436 measures rebuild cost on the large fixture.
- Q: How is "no duplicated editable timeline authority" demonstrated? → A: (1) the model type exposes only const queries and a static build from a const song (compile-time checks that the type has no non-const public operations used by tests and that queries return const views); (2) byte-identical song before/after build and query; (3) staleness: the model's source fingerprint differs after any song edit and `isCurrentFor` reports false; (4) a source check that no timeline file includes a persistence or workspace writer and that the model is not serialized.
- Q: Which fingerprint identifies the source snapshot? → A: SHA-256 of the canonical song JSON (the same canonical serialization used by the workbench fingerprint for songs without a plan); stored plan text is part of the song metadata, so plan changes also change it.
- Q: Which section does a note belong to when sections overlap? → A: The earliest-starting section (ties: lower index) whose range contains the note's start tick; overlapping sections are flagged and still displayed; nothing is refused.
- Q: What does a failed build show? → A: A typed error (`timeline.duplicate_track_id`, `timeline.section_range`, `timeline.too_many_notes`) and no model; the caller keeps showing the previous model marked stale. Notes with invalid ticks or pitch are skipped and counted, exactly like the MG-407 scene, so one bad note never hides the song.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the song's structure at a glance (Priority: P1)

A musician opens a generated song and sees an arrangement overview: a row of sections (intro, build, theme, ...)
across the top, one lane per track below, and in every lane the blocks ("clips") where that track plays inside each
section. Everything shown comes from the song itself.

**Why this priority**: The arrangement timeline is the professional-mode overview above the layered piano roll
(autocreator section 4); it is the base every later timeline feature (markers, lanes, range selection, navigation)
builds on.

**Independent Test**: Build the hierarchy from fixture songs and compare every section, lane and clip against an
independent brute-force derivation from the song's notes, sections and time map.

**Acceptance Scenarios**:

1. **Given** a song with sections and tracks, **When** the hierarchy is built, **Then** there is one section row entry per song section with its exact start and end tick, and one lane per track in song order.
2. **Given** a track with notes in three sections, **When** the hierarchy is built, **Then** its lane has exactly three clips, each bounded by its section and holding the exact note count and note extent of that section.
3. **Given** notes before the first section, between sections or after the last one, **When** the hierarchy is built, **Then** they appear in "unsectioned" clips so no note is ever missing from the overview.
4. **Given** a song without sections, **When** the hierarchy is built, **Then** each non-empty track has one clip covering its notes in whole bars.

---

### User Story 2 - The overview never becomes a second song (Priority: P1)

The musician edits notes, moves sections or undoes a change; the overview always reflects the current song and
offers no way to change music by itself. Any future edit started from the timeline goes through the song's normal
edit path.

**Why this priority**: Acceptance - no duplicated editable timeline authority (Round 3: one source of truth, no
competing mutable scores).

**Independent Test**: Build the hierarchy, check the song is byte-identical; edit the song and check a rebuilt
hierarchy reflects the edit and the old one reports itself stale; check the hierarchy exposes no mutation.

**Acceptance Scenarios**:

1. **Given** a song, **When** the hierarchy is built and queried, **Then** the song's serialized form is unchanged.
2. **Given** a hierarchy built from a song, **When** the song changes, **Then** the hierarchy reports it is stale for the new song and a rebuild matches the new song exactly.
3. **Given** the hierarchy, **When** a caller looks for a way to change sections, tracks or clips through it, **Then** there is none: it is read-only and is never saved.

---

### User Story 3 - Know where the structure came from (Priority: P2)

The musician sees whether the sections come from the stored MGL plan or only from the score (for example after
manual edits that the plan no longer describes), so they know whether re-compiling the plan would reproduce them.

**Why this priority**: Round 3 requires explicit plan detachment instead of silent recompilation.

**Independent Test**: Fixtures with no plan, a matching plan, a plan whose sections differ from the score, and an
unloadable plan report the expected plan status and per-section source.

**Acceptance Scenarios**:

1. **Given** a song without a stored plan, **Then** plan status is "none" and every section's source is "score".
2. **Given** a stored plan whose sections match the score's sections, **Then** plan status is "matched" and each section's source is "plan".
3. **Given** a stored plan whose sections differ, **Then** plan status is "detached" and differing sections are marked "score"; the score remains authoritative.
4. **Given** a stored plan that does not load, **Then** plan status is "unloadable" and the hierarchy is still built from the score.

### Edge Cases

- Empty song (no tracks, no sections): empty hierarchy, end tick 0, no error.
- Tracks with no notes: lane present with no clips.
- Overlapping sections in the score: every section is still shown; a note belongs to the earliest-starting section containing its start; the hierarchy flags the overlap.
- Sections with zero or negative length, negative start bar, or end beyond the supported tick range: refused with a typed error (the score is invalid for display); notes with invalid ticks are skipped and counted, like the piano roll scene.
- Duplicate track IDs: refused with a typed error.
- Very long songs (160+ bars, 100,000+ notes): built in one pass without per-note objects beyond the score's own notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST derive a three-level hierarchy (section row; track lanes; clips per track and region) from one immutable song snapshot.
- **FR-002**: Section boundaries MUST be the exact ticks of the section's start bar and end bar in the song's meter map.
- **FR-003**: Regions MUST partition the song timeline into section regions and unsectioned gaps; every valid note MUST belong to exactly one clip, by its start tick.
- **FR-004**: Each clip MUST record track ID, region, region tick bounds, note count, first note start and last note end, and the number of locked notes.
- **FR-005**: Track lanes MUST follow song order and carry stable track ID, name, role, mute, solo and lock as read from the song.
- **FR-006**: The hierarchy MUST be read-only: no operation on it changes the song, it holds no editable copy of notes, and it is never persisted.
- **FR-007**: The hierarchy MUST carry the fingerprint of the song snapshot it was built from and report whether it is current for a given song.
- **FR-008**: The hierarchy MUST report plan status (none, matched, detached, unloadable) and a per-section source (plan or score), the score always being authoritative.
- **FR-009**: Invalid input MUST produce typed errors (duplicate track ID, invalid section range) and leave nothing half-built.
- **FR-010**: The hierarchy MUST be available without any GUI toolkit or network and build in the core-only configuration.
- **FR-011**: The hierarchy MUST be rebuilt from the current snapshot after each song change; it MUST NOT offer incremental mutation.

### Key Entities

- **Section entry**: index, stable section key, label, type, start bar, bar count, begin/end tick, locked, source, overlap flag.
- **Region**: a section or an unsectioned gap with exact tick bounds.
- **Track lane**: track ID, name, role, mute/solo/lock, clips.
- **Clip**: track ID, region, tick bounds, note statistics.
- **Timeline hierarchy**: sections, regions, lanes, end tick, plan status, source fingerprint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixture (including randomized songs), 100% of sections, regions and clips equal an independent brute-force derivation.
- **SC-002**: 100% of notes with valid ticks are counted in exactly one clip.
- **SC-003**: Building and querying the hierarchy leaves the song byte-identical in 100% of runs.
- **SC-004**: A hierarchy built before any song edit is reported stale after the edit in 100% of tested edits.
- **SC-005**: A 160-bar song with at least 100,000 notes builds successfully in one pass; build time is measured and recorded.
- **SC-006**: The core-only configuration builds and runs the hierarchy tests.

## Assumptions

- Sections have no stored stable ID in the canonical score; the section key is derived from index, label and start bar. A future workspace schema may add stored IDs; the key format is versioned.
- "Clip" is a display grouping, not a stored object: MidiGenesis tracks are continuous note lists, so clips are derived by intersecting a track with sections.
- Plan comparison uses the stored MGL plan's sections (name and bar count, in order) against the score's sections (label and bar count).
- Existing functionality is preserved: the current studio timeline widget, piano roll and editors are not changed by this feature; the new model is additive.
- Rendering, interaction and keyboard access belong to MG-433..MG-436 and the shell features; this feature delivers the model only.
- Edits started from the timeline (later features) will go through the existing document/workspace edit path; the hierarchy offers none.
- Research: S510 (Ableton Live 12 Arrangement View), S511 (Cockburn et al. 2009 overview+detail review).
