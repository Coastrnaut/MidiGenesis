# Feature Specification: MG-3485 edit comparison lists notes, notation and expression apart

**Feature Branch**: `feat/r7-g091-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3485: the comparison of two revisions has three lists: notes, notation (spelling, ties,
metre) and expression (velocity, controllers, small timing). An edit of one kind shows in its own list only; one planted
edit per kind is tested. MG-1090 compares notes only and MG-2319 is about MusicXML export."

## Clarifications

### Session 2026-12-22

- Q: When a note's start moves by exactly the tolerance, which list does it go to? → A: expression (at most the tolerance is small timing); one tick more goes to notes.
- Q: Is the tolerance tied to the song's resolution? → A: yes, a sixteenth of the song's ticks per quarter (30 at 480).
- Q: How are controller changes listed? → A: one expression entry per track whose controller events differ, with the counts before and after.
- Q: Where does the comparison run? → A: as a pure function of the two scores in the core, beside the MG-383 version diff; no new CLI command or MCP tool in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what kind of change an edit made (Priority: P1)

A musician compares two versions of a song and wants to know at once whether the music itself changed (new, removed or
moved notes, other pitches), only how it is written (key, which decides spelling; metre; ties across bar lines), or only
how it is played (velocity, controllers, tempo, small timing nudges). The comparison gives three separate lists.

**Why this priority**: AC-1 and AC-2; a notation fix or a velocity pass must not look like a rewrite of the music.

**Independent Test**: Compare a planted song with copies that each carry one edit of one kind.

**Acceptance Scenarios**:

1. **Given** two identical versions, **When** compared, **Then** all three lists are empty.
2. **Given** a copy where one note's pitch is raised by 2, **When** compared, **Then** only the notes list has an entry
   (that note, field pitch).
3. **Given** a copy whose key changes from C major to E flat major, **When** compared, **Then** only the notation list has
   an entry (key).
4. **Given** a copy whose metre becomes 3/4 from bar 3 so that a whole-bar note now crosses a bar line, **When**
   compared, **Then** only the notation list has entries (metre, and ties for that note).
5. **Given** a copy where one note's velocity changes, **When** compared, **Then** only the expression list has an entry.
6. **Given** a copy with one controller event added to a track, **When** compared, **Then** only the expression list has
   an entry (controllers of that track).
7. **Given** a copy where one note starts 10 ticks later (within a 64th note), **When** compared, **Then** only the
   expression list has an entry (timing); the same note moved by a quarter note shows in the notes list only.

### Edge Cases

- A note added or removed is a notes entry; its ties are not listed again.
- A note whose start or length moved beyond the tolerance is a notes entry; its tie change is not listed again.
- A note moved to another track is a notes entry (track).
- A tempo change is an expression entry.
- Articulation is an expression entry (how a note is played).
- Notes are matched by their stable identity, as the version diff of MG-383 does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The comparison MUST give three lists for two revisions' scores: notes, notation and expression. Each entry
  names its field and, where it has one, the note or track.
- **FR-002**: Notes list: added and removed notes; pitch changes; track moves; start or length changes larger than the
  small-timing tolerance.
- **FR-003**: Notation list: key and key changes (which decide spelling); metre changes; and, for a note whose start,
  length and track did not change, a change of how many bar lines it crosses (ties).
- **FR-004**: Expression list: velocity, release velocity and articulation of a note; controller events of a track;
  tempo changes; start or length changes of at most the tolerance (a 64th note: a sixteenth of a quarter, 30 ticks at
  480 per quarter) when pitch and track are unchanged.
- **FR-005**: Each edit is listed once, in one list. Lists are sorted (by note id, then field; tracks by id; song fields by
  name), so the same pair always gives the same lists.
- **FR-006**: Tests backlog.mg3485.ac01 (three lists, identical pair empty) and backlog.mg3485.ac02 (one planted edit per
  kind in its own list only) MUST prove FR-001..FR-005.
- **FR-007**: Reads only: no provider, no network, no file access; the core stays Qt-free.

### Key Entities

- **Comparison entry**: list (notes, notation, expression), field, note id or track id (0 when none), plain text.
- **Three-list comparison**: the three lists and a plain-text summary of their counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 7 planted edits, exactly one list is non-empty and it is the expected one.
- **SC-002**: An identical pair gives 0 entries in each list.
- **SC-003**: Existing comparison results (MG-383 version diff) are unchanged: no existing test changes.

## Assumptions

- The product holds no per-note spelling; spelling follows from the key and key changes, so they stand for spelling.
- Ties are counted at bar lines; beat-level tie splitting belongs to the score writer and is not compared.
- The comparison works on the scores of the two revisions (as resolved by the existing version lookup).
