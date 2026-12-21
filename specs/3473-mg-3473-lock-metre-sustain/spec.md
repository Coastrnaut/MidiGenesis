# Feature Specification: Locked notes stay unchanged across a metre change with held notes

**Feature Branch**: `feat/g-checks-2`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3473 (source CX012-0172, from MG-1102): no locked-note case joins a metre change with mixed sustains. A broken lock
found here is a bug at once.

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Is the metre itself edited, or do the edited bars contain an existing metre change? → A: The song already has the change; the
  edit works on bars on both sides of it.
- Q: Which edits count? → A: A regeneration over the change and a hand move over the change. Whole-section edits already refuse bars
  of different length.
- Q: What does "shortened" mean for the planted fault? → A: The note keeps its start and pitch and ends at the metre change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rework the bars around a metre change without losing locked notes (Priority: P1)

A musician has a song that goes from 4/4 to 7/8. Some notes are held over the change: a long lead note, a pad chord, a bass
pedal. They lock those notes, each in the way that fits (the note, a range of bars, the section, the track), and ask for new
material in the bars on both sides of the change. The locked notes come back exactly as they were.

**Why this priority**: bar lengths differ on the two sides, so this is where a lock given in bars can end up at the wrong place,
and a held note is easily cut at the change.

**Independent Test**: edit the fixture song, save the song before and after as MIDI files, and compare the protected notes with a
reader that shares no code with the product.

**Acceptance Scenarios**:

1. **Given** a song with a 4/4 to 7/8 change and notes held over it, some protected by a note lock, a range lock, a locked section
   or a locked track, **When** the bars on both sides of the change are regenerated, **Then** every protected note has the same
   track, start, length, pitch and velocity in the file before and the file after, and new notes were written on the edited tracks.
2. **Given** the same song, **When** an unlocked note is moved over the change by hand, **Then** the protected notes are the same.
3. **Given** the same song, **When** an edit would shorten, move or delete a protected held note, **Then** it is refused and the
   song is unchanged.

### User Story 2 - A shortened held note is caught and named (Priority: P1)

A maintainer needs to know that the comparison would notice a broken lock.

**Independent Test**: compare the song before with a copy in which one held protected note is shorter.

**Acceptance Scenarios**:

1. **Given** a copy of the edited song in which one held protected note is cut at the metre change, **When** the comparison runs,
   **Then** it fails and names the note by track, start and pitch, with the length before and after.

### Edge Cases

- A protected note that starts before the edited bars and sounds into them.
- A protected note that starts in the last 4/4 bar and ends inside the first 7/8 bar, and one that sounds over several 7/8 bars.
- A held note that only touches the locked range with its tail is protected; it starts outside the range.
- Protected notes of the same pitch and start, but on two tracks, are compared per track.
- Two notes of the same pitch and start on one track cannot be told apart in a MIDI file (the export rule shortens one of them), so the
  fixture has none; the Keys hold two different pitches.
- A new note that would sound in a locked range is left out rather than written over the lock.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fixture MUST have a 4/4 to 7/8 change, held notes of at least three different lengths that sound over it, and
  protected notes under each of the four lock kinds: note, range of bars, section, track.
- **FR-002**: After a regeneration of bars on both sides of the change, and after a hand edit that moves an unlocked note over the
  change, every protected note MUST be unchanged in track, start, length, pitch and velocity.
- **FR-003**: The comparison MUST read the saved MIDI files with a reader that shares no code with the product, and MUST take the
  list of protected notes from a hand-written table, not from the product.
- **FR-004**: The comparison MUST name every protected note that differs, by track, start and pitch, with the length found.
- **FR-005**: The test MUST include a planted file in which one held protected note is shortened, and MUST fail when that file
  passes the comparison or when the message does not name the note.
- **FR-006**: A direct edit that shortens, moves or deletes a protected held note MUST be refused with the song unchanged.
- **FR-007**: The regeneration MUST have added notes on both sides of the change; an edit that changed nothing does not count.

### Key Entities

- **Protected note**: a note under any lock, described by track, start, length, pitch and velocity.
- **Edited file, planted file**: the song after the edit; the same song with one protected note cut.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the protected notes in the table are found unchanged in every edited file.
- **SC-002**: The planted file is rejected and the message names exactly the one shortened note.
- **SC-003**: Every one of the four lock kinds has at least one protected note held over the change.

## Assumptions

- "An edit across the change" is a regeneration of bars on both sides plus a hand move over the change. Edits that move whole
  sections already refuse songs whose bar lengths differ in the moved range (MG-437), so they are out of scope.
- The edit is offline and seeded; no provider is contacted.
- Depends on MG-1102 (the independent readers) and MG-1059 (scoped regeneration). Neither changes.
- If a lock turns out to be broken, its fix belongs to this feature.
