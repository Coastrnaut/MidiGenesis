# Feature Specification: Seam reading with an onset window

**Feature Branch**: `feat/r7-g147-album` (spec folder `specs/1983-mg-1983-album-system-create`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1983 (album, system: create; source CAP-0416, unit R-IDEA-44217:res1). AC-1: The window is an option in
ticks, defaulting to the humaniser's maximum onset shift. A planted onset moved within that window across the boundary
gives the same seam value as the grid onset. Frozen E17 scoring stays on the unhumanised realisation and is not rerun.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Which tracks does the window apply to? → A: Every track the frozen seam reading reads (it decides what it scores);
  the window moves onsets only.
- Q: Is this a new command or an option of an existing one? → A: A new read-only album command for one track, so the
  default window applies without changing any existing command's output.
- Q: Which note changes when a moved note would overlap the next note of the same pitch? → A: None; the reading moves
  onsets only and keeps every note (the seam measures read onsets and pitches).

## User Scenarios & Testing *(mandatory)*

The actor is the system reading the joins between sections of an album song. A humanised note that starts a few ticks
before a section boundary belongs to the section after it; read on its raw onset it would count on the wrong side.

### User Story 1 - Seam values that ignore small onset shifts at a boundary (Priority: P1)

The person asks for the seam reading of one album track with an onset window. Notes that start within the window of a
section boundary are read as starting at the boundary, so a humanised song reads like its grid version.

**Why this priority**: Without the window, timing humanisation alone can change the join measures.

**Independent Test**: `cli.studio.album_seam_onset_window` compares a grid song with the same song whose first note
of a section starts 12 ticks early.

**Acceptance Scenarios**:

1. **Given** a song whose first note after a boundary is moved 12 ticks before it, **When** the seam reading runs with
   the default window (20 ticks), **Then** every seam value equals the grid song's.
2. **Given** the same song, **When** the window is 0, **Then** the reading is the plain frozen seam reading and differs
   from the grid song where the moved note changes a measure.
3. **Given** a window outside 0..480, **When** the reading is asked for, **Then** it is refused with a usage error and
   nothing is read.
4. **Given** any window, **When** the reading runs, **Then** the album and its songs are unchanged.

### Edge Cases

- No section boundary: nothing is moved; the report lists no boundaries.
- A note within the window of two boundaries is read at the nearer one (the earlier when equally near).
- A note already on the boundary is not counted as moved.
- Unknown track, or a track without music: usage or export-track error, as the other album commands.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The window MUST be an option in ticks, 0..480, default 20 (the humaniser's maximum onset shift).
- **FR-002**: Every note whose onset lies within the window of a section boundary (a section start after the song's
  first tick) MUST be read as starting at that boundary, its duration kept; no other note changes.
- **FR-003**: The seam values MUST be the frozen seam measures read on that reading; the frozen definitions, the
  frozen E17 scoring and its unhumanised realisation are unchanged and E17 is not rerun.
- **FR-004**: The report MUST give the window, per boundary the bar, the sections on each side, the number of onsets
  read at the boundary and the seam values, and the moved total.
- **FR-005**: Read-only, offline, deterministic; the album and songs are not changed; no metric registry row.

### Key Entities

- **Onset-window reading**: window, boundaries (bar, sections, moved onsets, seam values), moved total.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the default window, 100% of seam values of the shifted song equal the grid song's.
- **SC-002**: With window 0, at least one seam value of the shifted song differs from the grid song's in the test.
- **SC-003**: Windows -1 and 481 are refused.
- **SC-004**: Two runs give identical output; the album head is unchanged.

## Assumptions

- The frozen seam measures (MG-756) and the humaniser's default maximum onset shift (20 ticks) exist unchanged.
- E17 records are not touched by this feature.
