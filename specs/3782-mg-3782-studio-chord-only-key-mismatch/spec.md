# Feature Specification: Chord-only song not empty; declared vs estimated key (MG-3782)

**Feature Branch**: `feat/g-studio-window-3`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-3782, split from MG-1696 (CAP-0247) AC-6 and AC-7. AC-6: a song that holds only chords is not shown as
empty; test `backlog.cap_0247.ac06_chord_only_song_not_empty` [fail: the view says empty song]. AC-7: the studio shows
both the declared and the estimated key with a mismatch flag; a transposed copy is flagged, a matching song is not, and
an empty section shows undefined; test `backlog.cap_0247.ac07_declared_vs_estimated_key` [fail: a transposed copy shows
no mismatch, or an empty section shows a key].

## Already met (evidence)

- The key estimate from the notes alone exists (MG-736 notes-only mode) and reports "cannot be estimated" for a song
  with no pitched note (MG-3519); the command line adherence report uses it. The studio window shows neither the
  estimate nor a comparison with the declared key.
- Panels that need music show an empty state "The song has no notes yet." when no track has a note; that rule ignores
  the song's chords, so a chords-only song (for example a chord sketch from a plan) is shown as empty.

## Clarifications

### Session 2026-12-20

- Q: Which estimate settings does the row use? → A: The notes-only key estimate with its default settings (the same estimate the adherence report calls "realised key"), so the studio and the command line read the notes the same way.
- Q: What exact words does a row use? → A: `<span>: declared <key>, estimated <key>` followed by ` - MISMATCH` when flagged; an undefined estimate reads `estimated undefined (no pitched note)` or `estimated undefined (flat pitch-class distribution)`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A chord sketch is not an empty song (Priority: P1)

A musician has a song that so far holds only a chord progression. The studio must treat it as a song with content:
panels show it, not the "no notes yet" empty state.

**Independent Test**: load a song with chords and no notes into the studio window; read each panel's empty state.

**Acceptance Scenarios**:

1. **Given** a song with chords and no notes, **When** it is shown, **Then** no panel shows the empty-song state.
2. **Given** a song with neither chords nor notes, **When** it is shown, **Then** the empty-song state is shown as today.

### User Story 2 - Declared and estimated key side by side (Priority: P1)

A musician wants to know whether the music sounds in the key the song declares. The Inspector shows, for the song and
for each section, the declared key, the key estimated from the notes, and a mismatch flag.

**Independent Test**: load a song whose notes are in its declared key, a transposed copy (notes moved, declared key
kept), and a song with one empty section; read the key rows.

**Acceptance Scenarios**:

1. **Given** a song whose notes fit its declared key, **When** the key rows are shown, **Then** each row shows both keys
   and no mismatch.
2. **Given** a copy of that song with every pitched note transposed up two semitones and the declared key unchanged,
   **When** the rows are shown, **Then** the song row and each sounding section row are flagged as mismatches.
3. **Given** a section with no pitched note, **When** its row is shown, **Then** the estimated key reads "undefined" and
   no mismatch flag is shown.

### Edge Cases

- A song with no sections: only the whole-song row is shown.
- A key change inside the song: each section is compared with the key declared at its first bar.
- Only drum notes in a section: no pitched note sounds, so the estimate is undefined.
- A flat pitch-class distribution: the estimate is undefined, as the estimator reports. A tie between keys is not
  undefined: the estimator's rule picks one (lowest tonic, major first) and the row compares that key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song MUST count as having content when any track has a note or the song has at least one chord.
- **FR-002**: Every studio view that shows the empty-song state MUST use that rule.
- **FR-003**: The Inspector MUST show one key row for the whole song and one per section, in section order.
- **FR-004**: Each row MUST show the declared key in force at the row's start and the key estimated from the row's
  pitched notes only (chords and the declared key are not read by the estimate).
- **FR-005**: The estimate MUST read "undefined" when no pitched note sounds in the row's span or the pitch-class
  distribution is flat; such a row MUST carry no mismatch flag.
- **FR-006**: A row MUST be flagged as a mismatch exactly when the estimate is defined and its tonic or mode differs from
  the declared key's.
- **FR-007**: The rows MUST follow the song: they refresh when the song changes.

## Success Criteria *(mandatory)*

- **SC-001**: A chords-only song shows the empty-song state in 0 panels.
- **SC-002**: For the matching song 0 rows are flagged; for the transposed copy 100% of the sounding rows are flagged.
- **SC-003**: An empty section shows "undefined" and no flag in 100% of cases.
- **SC-004**: Both acceptance tests pass offline.

## Key Entities

- **Key row**: span (whole song or section label and bars), declared key, estimated key or undefined, mismatch flag.

## Assumptions

- "Mode" for the comparison is major or minor; a declared modal scale counts by its third (dorian, phrygian, locrian,
  aeolian as minor; lydian, mixolydian, ionian as major).
- The rows are text lines in the Inspector dock, readable by screen readers; no new editing control.
