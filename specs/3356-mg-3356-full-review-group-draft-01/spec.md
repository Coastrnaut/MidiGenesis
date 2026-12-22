# Feature Specification: Seam row attribution (MG-3356, full-review group DRAFT-01)

**Feature Branch**: `feat/r7-g004-studio-cli`
**Created**: 2026-12-21
**Status**: Draft
**Input**: Full-review group DRAFT-01, 27 asks: 25 x "pitch-jump row names the track that produced the jump" (pg CX007-0103..0128), CX013-0044 (the density step row states its sign and the track that moved most), CX015-0185 (each seam row gives the bar range to audition).

## Clarifications

### Session 2026-12-21

- Q: Which notes count as "the last melody note before" and "the first after" a boundary? → A: The seam metric's own notes: the melody line (highest note per onset over the melody tracks), last onset in the section before the boundary and first onset in the section after; the attribution is accepted only when those two notes reproduce the reported jump, else `not_reproduced` (recommended: never re-define the frozen metric).
- Q: Over which bars is the per-track density change measured? → A: The same two bars the row's existing density step uses (the bar holding the boundary minus the bar before it), per track, onsets with a duration per quarter note, so the per-track changes add up to `density_step_signed`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which track made a pitch jump (Priority: P1)

A person reading the seam table (`studio lab seam-table`) sees a large pitch jump at a section boundary and wants to know which part caused it. Each boundary row names the track of the last melody note before the boundary and the track of the first melody note after it.

**Why this priority**: 25 of the 27 asks are this one; without it a jump cannot be traced to a part.

**Independent Test**: Run the seam table on a small plan with two lead tracks, one ending the section and the other starting the next; the row names both tracks.

**Acceptance Scenarios**:

1. **Given** a boundary whose last melody note before it is on track "Lead A" and whose first melody note after it is on track "Lead B", **When** the seam table is produced, **Then** the row gives `pitch_jump_from_track` "Lead A" and `pitch_jump_to_track` "Lead B", and the pitch difference of those two notes equals the reported `pitch_jump_semitones`.
2. **Given** a boundary with no melody note before it (the jump is unknown), **When** the table is produced, **Then** both track fields are null and `pitch_jump_attribution` gives the reason `no_jump`.
3. **Given** a boundary where the notes found cannot reproduce the reported jump, **When** the table is produced, **Then** both track fields are null and `pitch_jump_attribution` is `not_reproduced`; a track is never named on a guess.

### User Story 2 - See the sign and the track behind a density step (Priority: P2)

The row states the signed density step (already present as `density_step_signed`) and names the track whose onsets per quarter note changed most between the bar before the boundary and the bar holding it, with that track's signed change.

**Independent Test**: A plan where only the drums thin out at a boundary gives the drums track with a negative change.

**Acceptance Scenarios**:

1. **Given** a boundary where the drum track drops from 4 to 1 onsets per quarter and other tracks are steady, **When** the table is produced, **Then** `density_step_track` is the drum track and `density_step_track_signed` is -3.
2. **Given** two tracks with the same largest absolute change, **When** the table is produced, **Then** the earlier track (score order) is named.
3. **Given** a row whose density step is null, **Then** both density track fields are null.

### User Story 3 - Know which bars to audition (Priority: P3)

Each row gives `audition_from_bar` (the bar before the boundary) and `audition_to_bar` (the boundary bar), 1-based, so a person can play exactly the seam.

**Acceptance Scenarios**:

1. **Given** a boundary at bar 9, **Then** the row gives audition bars 8 to 9.
2. **Given** a boundary at bar 1 (no bar before), **Then** both audition bars are 1.

### Edge Cases

- Several melody tracks sound at the same onset: the melody note is the highest note at that onset (the seam metric's own rule); the named track is the first track in score order holding that note.
- A track with no name is named by its role, as the MIDI export names it.
- No track changes density (all changes 0): `density_step_track` is null and `density_step_track_signed` is 0.
- Record fields that existed before keep their values exactly; the new fields are added only to the rows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each seam-table boundary row MUST carry `pitch_jump_from_track` and `pitch_jump_to_track` (track names) whenever the reported pitch jump is known and reproduced by the attributed notes.
- **FR-002**: When the jump is unknown the row MUST carry null track fields and `pitch_jump_attribution` "no_jump"; when the attributed notes do not reproduce the reported jump, "not_reproduced"; otherwise "reproduced".
- **FR-003**: Each row MUST carry `density_step_track` and `density_step_track_signed`: the track with the largest absolute per-track change of onsets per quarter note (bar holding the boundary minus the bar before it, the bars the row's density step uses), ties to the earlier track; the per-track changes sum to `density_step_signed`; both null when the row's density step is null.
- **FR-004**: Each row MUST carry `audition_from_bar` = max(1, boundary bar - 1) and `audition_to_bar` = boundary bar.
- **FR-005**: Every field the record and its rows carried before this feature MUST keep its value byte for byte for the same input and seed; the seam metric definitions and their frozen files MUST NOT change.
- **FR-006**: The attribution MUST be computed offline from the realised notes, with no provider contact and no file written.

### Key Entities

- **Seam row**: one section boundary of a seam-table record; gains six attribution fields (from/to track, attribution status, density track and its signed change, audition bars).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted two-lead plan, 100% of rows with a known jump name the correct from and to tracks (checked against the planted notes).
- **SC-002**: On a planted plan where one track thins out, the density track and its sign are correct for every boundary.
- **SC-003**: For the existing seam-table test inputs, every pre-existing record and row field is identical before and after (0 changed values).
- **SC-004**: Two planted faults are caught: swapping the from/to tracks, and naming a track when the jump is not reproduced.

## Assumptions

- The track named is the score track holding the note; the MIDI export writes score track i as SMF track i+1 after the conductor track.
- The studio panel showing the attribution and a mute-the-track audition are a proposed split (not built here); no other asks need a missing predecessor.
- The E17 study reads only its existing row fields, so the added fields do not change it.
