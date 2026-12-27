# Feature Specification: Recovery of unsaved work counts a complete record that lost only its final line break

**Feature Branch**: `fix/recovery-record`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-4202 (found by the independent reader of 2026-12-22 in MG-3913, confirmed by the lead)

## Context

The studio saves a song file (`.mgproj`) that was changed but not saved to a recovery file, again and again. Each autosave adds one record: a header
line with the length and the check sum, then the song in one line, then a line break. After a crash the newest record that is whole is offered.

A crash can cut a record anywhere, also just before its last character, the line break. The song in that record is whole. The next session adds its
records directly behind it. Until 22 December 2026 such a record counted. Since MG-3913 it counts only when a line break or the end of the file
follows, so it is passed over as soon as anything else follows. If the records after it are damaged too, the person gets an older state of the song,
or no offer at all, although a newer whole one is in the file.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Does anything have to follow the song before a record counts? → A: No. Length and check sum decide. MG-3913 asked for a line break or the end of
  the file only to save time.
- Q: What keeps the reading fast then? → A: The song in a record is one line. A record whose stated length goes past the end of that line cannot be
  whole and is passed over without its check sum. So no part of the file is read for more than one record.
- Q: Does a record with a right check sum count when its song has a real line break in it? → A: No. This program has never written one, and allowing it
  would let a damaged file take a time that grows with the square of its length.
- Q: What if two header texts stand on one line, one behind the other? → A: Only the last one can be a header, because a header ends with a line break.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The newest whole autosave is offered (Priority: P1)

A person's computer stops during an autosave and stops again later, during the first autosave of the next session. The first of these records lacks
only its line break, the second is torn. At the next start the studio offers the song of the first record.

**Why this priority**: it is work that is on the disk and is not offered today.

**Independent Test**: recovery files made byte by byte, read by the recovery and by the ways a person reaches it.

**Acceptance Scenarios**:

1. **Given** a whole record A without its line break and directly behind it a torn record, **When** the work is recovered, **Then** the song is A's.
2. **Given** a whole record A without its line break and directly behind it a whole record B, **When** the work is recovered, **Then** the song is B's.
3. **Given** an older whole record, then A without its line break, then a torn record, **When** the work is recovered, **Then** the song is A's, not
   the older one.
4. **Given** a whole record A without its line break and behind it bytes that are no record, **When** the work is recovered, **Then** the song is A's.
5. **Given** the file of scenario 1, **When** the person starts the studio and answers "Yes" to the question about unsaved work, **Then** A's song is
   in the window.
6. **Given** the file of scenario 1, **When** the person imports it on the command line, **Then** the imported song is A's.

---

### User Story 2 - Damage is handled as before, and quickly (Priority: P1)

A recovery file is damaged in other ways. The result is the same as today. A long damaged file does not hold up the start of the studio.

**Why this priority**: the rule that decides what counts is widened, and the start of the studio waits for the answer.

**Independent Test**: the damage cases of MG-3913, and long files that are made to be slow to read.

**Acceptance Scenarios**:

1. **Given** each damage case of MG-3913 (wrong check sum, wrong length, torn header, torn song, a song with the text of a header in it), **When** the
   work is recovered, **Then** the result is the same as before this feature.
2. **Given** a file in which no record is whole, **When** the work is recovered, **Then** nothing is offered, as before.
3. **Given** a whole record and behind it tens of thousands of false headers, each of which claims the rest of the file, **When** the work is
   recovered, **Then** the whole record is offered in less than 10 seconds.
4. **Given** a whole record and behind it one line with hundreds of thousands of header texts, **When** the work is recovered, **Then** the whole
   record is offered in less than 10 seconds.

### Edge Cases

- The record without its line break is the last one in the file: it counts, as before.
- Several such records follow each other: the newest whole one counts.
- The song itself holds the text of a header (for example in its title): when the record counts, the search goes on behind the song, not inside it.
  When it does not count, the text inside is tried like any other and counts only by the same rule.
- A false header claims a length that ends inside another record: it goes past the end of its line, so it does not count.
- A torn header with the next record on the same line: the next record is found.
- The line break was changed into another character: the record counts, since its length and check sum fit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recovery MUST count every record whose song is one line and has the stated length and check sum, whatever follows the song.
- **FR-002**: After such a record the search MUST go on at the first character behind the song, so that a header that starts there is found. After a
  record that does not count it MUST go on at the next header text, also when that stands on the same line.
- **FR-003**: Of all records that count, recovery MUST return the last one in the file.
- **FR-004**: A record whose length or check sum does not fit MUST NOT count. Neither does one whose stated length goes past the end of the line. Neither does one with the length 0, and a header text counts as a header only when its line break comes before the next header text.
- **FR-005**: The work done for a file MUST be bounded by a fixed multiple of its length, for every content, damaged or not.
- **FR-006**: What is written to the recovery file MUST NOT change, and neither do the messages when nothing can be recovered.

### Key Entities

- **Record**: header line with length and check sum, the song in one line, a line break. The format stays as it is.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every file of story 1 the newest whole song is recovered (6 of 6 scenarios), two of them the way a person goes.
- **SC-002**: All damage cases of MG-3913 give the same result as before (5 of 5, and the file without a whole record). An autosave writes the same bytes as before.
- **SC-003**: Each of the two long files of story 2 is read in less than 10 seconds. The work that FR-005 forbids would take minutes for them.
- **SC-004**: With the rule of MG-3913 put back, scenario 1 of story 1 fails.

## Assumptions

- The song in a record is one line. It has been written that way since the first version, and line breaks inside a title or a text are written as two
  characters. A record whose song has a real line break in it was not written by this program.
- Songs in a song folder do not use this file; nothing changes for them.
- MG-3913 stays as recorded; its amendment 001 points here.
