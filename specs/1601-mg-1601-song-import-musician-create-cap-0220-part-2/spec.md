# Feature Specification: A refused large MIDI file names its size and the limit

**Feature**: MG-1601 | **Created**: 2026-12-12 | **Status**: Implemented
**Source**: CAP-0220 part 2, AC-2. Nearest: MG-017 (MIDI import limits), MG-1038 (a refusal names the place in the file).

## Background

The MIDI reader has fixed limits: 64 MiB for a file, 256 tracks, 4,000,000 events, 1 MiB for one text or system message, and a last time
of 2^40 ticks. A file over a limit is refused with "exceeds size limit", without the two numbers. In the Studio the person reads only "is not a standard
MIDI file", which is not true for such a file.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: What does the message say when the true number is not known? → A: "at least" the number counted so far, which is one over the limit, and the limit; the reader stops there (2026-12-21: before, it said only "more than" the limit)
- Q: Which files does the time hold for? → A: 200,000 notes in 16 tracks, about 2 MB
- Q: Does the plain reader change too? → A: Only the text of these refusals; codes and limits stay

## User Scenarios & Testing

### User Story 1 - Know why a file is refused (Priority: P1)

A musician opens a very large file and reads how large it is and what is allowed, so that they can split it.

**Why this priority**: without the numbers the person cannot do anything about it.

**Independent Test**: open one file over each limit and read the message.

**Acceptance Scenarios**:

1. **Given** a file over one of the limits, **When** it is opened, **Then** it is refused, the message has the actual value and the limit, and
   nothing is imported.
2. **Given** such a file, **When** it is opened in the Studio, **Then** the message says that it is over a limit, with both numbers, and the song
   is unchanged.

### User Story 2 - A large file within the limits opens (Priority: P2)

A musician opens a file with 200,000 notes.

**Why this priority**: the files of most people are far smaller.

**Independent Test**: open a made file with 200,000 notes and measure the time.

**Acceptance Scenarios**:

1. **Given** a file with 200,000 notes in 16 tracks, **When** it is read as a song, **Then** this takes at most 60 seconds.

### Edge Cases

- Events are counted until the limit; a larger file says "at least 4000001 events, limit 4000000 events", because the rest is not read.
- A file over 64 MiB is not read at all; its size comes from the file system.
- Two limits are exceeded: the first one that the reader meets is named.

## Requirements

### Functional Requirements

- **FR-001**: A refusal for the size of the file, the number of tracks or events, the size of a text or system message, or the last time MUST name the
  actual value and the limit with their unit.
- **FR-002**: The codes of the refusals and the place in the file at the end of the message MUST stay as they are.
- **FR-003**: The Studio MUST say that the file is over a limit and show that message, instead of "is not a standard MIDI file". The command line
  and the import into a song folder MUST show the same message.
- **FR-004**: No limit may change.
- **FR-005**: A file with 200,000 notes MUST be read as a song within 60 seconds in the release build.

### Key Entities

- **Limit**: the largest value the reader accepts for one property of a file.

## Success Criteria

- **SC-001**: For each of the 6 limits a file just over it is refused with both numbers in the message.
- **SC-002**: 200,000 notes are read within 60 seconds.

## Assumptions

- 60 seconds is a wide bound against a runaway, not a promise of speed; loaded build machines must hold it too. The lead left the bound open.
- Other refusals in the Studio keep their text; MG-3460 gives them their own reason.
