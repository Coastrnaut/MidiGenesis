# Feature Specification: What a song keeps through export and import

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1532: AC-1: after export and import the chords and each track role are restored. AC-2: bank selects stay in front of their program change when an articulation map is used. AC-3: a solo neither changes an export nor is changed by it. AC-4: the AI mark is read back on import. AC-5: a plain .mid export can also write an export report. AC-6: the report names the song version. AC-7: the list of planned files follows the choice of tracks and equals the written files.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How are roles written? → A: With `--song-marks`, as a marked text on the part's track (the chords are MG-1527).
- Q: Is the report of a plain export on by default? → A: No, `--export-report` writes it, because a second file beside the song would surprise today's scripts.
- Q: Where does the imported AI mark go? → A: Into the song's information under `ai_provenance`, word for word. It is not written again unless the mark is asked for.
- Q: What is the choice of tracks in the guided export? → A: "Leave out muted tracks", off by default.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song is still itself (Priority: P1)

A musician exports with marks, imports the file and finds the bass as bass and the lead as lead.

**Why this priority**: roles decide what the AI and the checks do with a track.

**Independent Test**: export, import, compare roles.

**Acceptance Scenarios**:

1. **Given** tracks whose sounds do not tell their role, **When** the song is exported with marks and imported, **Then** every role is the same.
2. **Given** a file that carries the AI mark, **When** it is imported, **Then** the song's information holds the mark's text.

### User Story 2 - The sounds are right (Priority: P1)

A producer uses an articulation map and bank selects; every bank select still comes before its program change.

**Why this priority**: a late bank select calls up the wrong instrument.

**Independent Test**: export with a map and read the order.

**Acceptance Scenarios**:

1. **Given** a bank select and a program change at the same time in the middle of a track, **When** the song is exported with an articulation map, **Then** the bank select is written first.
2. **Given** a soloed track, **When** the song is exported, **Then** the files are the same as without solo and the track is still soloed.

### User Story 3 - I can see what changed (Priority: P2)

A musician exports a MIDI file with `--export-report` and reads which notes were shortened and for which version of the song.

**Why this priority**: a changed note is otherwise found by ear.

**Independent Test**: export a song with overlapping notes and a mode.

**Acceptance Scenarios**:

1. **Given** overlapping notes of one key and a key in a mode, **When** the song is exported with the report, **Then** the report lists both and names the version.
2. **Given** a choice of tracks, **When** the list of files is shown and then exported, **Then** both have the same names.

### Edge Cases

- Two marks give one track different roles: neither is used.
- A format 0 file holds all parts in one track: the role is found by the channel. Parts that share a channel become one part there; when their roles differ, none is used.
- More parts than channels, in the usual file with one track per part: every part keeps its role, also when channels repeat.
- A song read from a file with `--input` gets a new version id in every run; the version token is the same for the same music.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With the marks option the export MUST write each part's role, and the import MUST restore it.
- **FR-002**: In a production export with an articulation map a bank select MUST come before a program change of the same time.
- **FR-003**: Solo MUST NOT change any exported byte, and export MUST NOT change the song.
- **FR-004**: The import MUST keep the text of an AI mark, and a later export MUST NOT write it again without `--ai-provenance`.
- **FR-005**: `studio export --export-report` MUST write a report for MIDI, score and package that lists every difference and names the version. With another format it MUST be refused before anything is written.
- **FR-006**: The guided export MUST offer to leave out muted tracks, and its list MUST equal the written files.
- **FR-007**: Without these options exported bytes MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100 % of the roles come back from a file with one track per part.
- **SC-002**: The report lists 100 % of the planted differences.
- **SC-003**: The shown and the written lists are equal in every checked choice.

## Assumptions

- Licence marks are not written today, so there is none to read back.
