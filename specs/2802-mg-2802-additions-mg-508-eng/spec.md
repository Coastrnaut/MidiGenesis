# Feature Specification: Accepted notes name their candidate, and held notes at the edge of a selection

**Feature Branch**: `feat/g-task-runs`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2802 (additions to MG-508): "AC-1: note-level provenance naming the candidate on accepted notes | AC-2: selection boundary crossing a sustained/tied note"

## Background

MG-508 lets a person take part of an assistant's candidate: some tracks, some bars. The decision that is stored names the candidate
and the selection. Two things were missing.

- **Per note.** The record says "bass, bars 1-2 of candidate X", but nobody could ask of one note whether it came from X.
  `studio song lineage` (MG-3048) lists the versions that changed a phrase; it does not name the candidate and does not go note by note.
- **Held notes.** A note belongs to the bar where it starts. When the candidate shortens a note held from bar 2 into bar 3 and writes
  a new note of the same pitch in bar 3, taking only bar 3 leaves the old held note sounding into the new one. The preview called that
  safe, although neither the song nor the candidate had two such notes at once, and MIDI cannot play both.

A **tied note** is stored as one held note in this product, so both words mean the same case here.

## Clarifications

### Session 2026-12-21

- Q: Is the origin stored with each note? → A: No; it is worked out from the stored versions and acceptances, so older songs have it
  too and the song format stays the same (FR-004).
- Q: What if a taken note is changed later? → A: It still names the candidate, marked as changed since (FR-001).
- Q: How is a tied note treated? → A: As one held note; the product stores ties as one note (Background).
- Q: Should a held note over the edge be cut? → A: No; notes are never cut. A clash is refused with the advice to widen the selection
  (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask where a note came from (Priority: P1)

After taking parts of several candidates, a person asks which of the notes in a phrase came from which candidate.

**Why this priority**: it is the first acceptance criterion.

**Independent Test**: accept part of a candidate, edit one of the taken notes, accept a whole other candidate; compare the answer for
every note with a table written from those actions.

**Acceptance Scenarios**:

1. **Given** two bass notes taken from a candidate, **When** the origins of the phrase are asked for, **Then** these two notes name the
   candidate, its content identity and the version that accepted them, and no other note names a candidate.
2. **Given** a taken note that the person changed afterwards, **When** its origin is asked for, **Then** it still names the candidate
   and says that it was changed since, and by which version.
3. **Given** a candidate that was taken as a whole, **When** origins are asked for, **Then** its notes name it in the same way.
4. **Given** an earlier version that cannot be read, **When** origins are asked for, **Then** the notes that depend on it are "unknown",
   never "written by the person".

### User Story 2 - A held note at the edge of the selection (Priority: P1)

A person takes bars of a candidate where notes are held over the first or the last bar line of the selection.

**Why this priority**: it is the second acceptance criterion; the wrong answer damages the song.

**Independent Test**: previews of a candidate with held notes over both edges, compared with written results.

**Acceptance Scenarios**:

1. **Given** a taken note that starts in the selection and is held past its end, **When** it is accepted, **Then** it is taken whole.
2. **Given** a changed note that starts before the selection and is held into it, **When** the selection is previewed, **Then** it is not
   taken and the preview names it.
3. **Given** a taken note that would sound together with another note of the same pitch on the same track, where neither the song nor the
   candidate has the two together, **When** it is previewed, **Then** the preview is unsafe, names both notes and advises to widen the
   selection; accepting it is refused and nothing is stored.
4. **Given** the wider selection, **When** it is previewed, **Then** it is safe.

### Edge Cases

- The held note ends exactly on the bar line: it does not cross the edge and there is no clash.
- Two notes of one pitch overlap in the song or in the candidate already: this is not caused by the selection and is not refused.
- The same pitch on another track: no clash.
- A whole-song selection has no edge: nothing is listed and the clash rule does not apply.
- The candidate removes the held note and the removal is outside the selection: same as a shortened note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a phrase (one track, a range of bars, one version) the product MUST be able to say for every note: the version that
  last wrote it, its author, the candidate it was accepted from (version and content identity) or none, the version that accepted it, and
  whether it was changed after that.
- **FR-002**: A note MUST name a candidate only when an acceptance recorded that candidate and the candidate holds the same note.
- **FR-003**: When a version on the way back cannot be read, the note MUST be marked unknown with that version and the reason.
- **FR-004**: The origins MUST come from stored versions only; asking MUST NOT write anything.
- **FR-005**: The question MUST be available from the command line as an option of the existing phrase history; without the option its
  answer MUST stay as it was.
- **FR-006**: A preview MUST list every note changed by the candidate, in the selected tracks, that is held over an edge of the selected
  bars, and say whether it is taken.
- **FR-007**: A preview MUST be unsafe when the result has a taken note sounding together with another note of the same pitch and track,
  and neither the current song nor the candidate has that pair together. The problem MUST name both notes.
- **FR-008**: Accepting such a preview MUST be refused with nothing stored.

### Key Entities

- **Note origin**: note, place, pitch, last version, author, candidate, content identity, accepting version, changed since, unknown.
- **Held note**: note, first and last bar it sounds in, taken or not.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a song with a partial acceptance, an edit of a taken note and a full acceptance, 100% of the notes have the origin of a
  table written from the actions.
- **SC-002**: Planted false answers (candidate missing, candidate on a note of the person, changed note not marked, other candidate) are
  all found by the same comparison.
- **SC-003**: A held note over each edge gives the written result in all listed cases; every clash is refused with nothing stored.
- **SC-004**: All existing checks of selective acceptance pass unchanged.

## Assumptions

- A note belongs to the bar where it starts (MG-508); this is not changed.
- The candidate's prompt or transcript is not read and not shown.
- No new window or button; the comparison panel shows problems of a preview as text already.
