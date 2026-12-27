# Feature Specification: A one-track MIDI file opens as separate parts, or says what it could not separate

**Feature**: MG-1606 | **Created**: 2026-12-22 | **Status**: Draft
**Source**: CAP-0221, source unit R-IDEA-10103. Nearest: MG-333 (legacy import), MG-248, MG-014, MG-1037.

## Background

Many MIDI files of other programs are "format 0": one track that carries every instrument, each on its own MIDI channel. A musician who imports such
a file wants one part per instrument, each with a sensible role (drums, bass, piano and so on), not one lane holding everything. The import already
splits a track by channel and guesses each part's role from its channel and instrument. No test holds this for a format 0 file, and one case is
silent: a channel that switches instrument in the middle of the song stays one part, so the musician cannot tell that two instruments were merged.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Does the warning apply only to format 0 files? → A: No; to any file track with a mid-song instrument change on a channel (format 1 too), because the musician cannot separate those notes either
- Q: How does the command-line import show it? → A: One line per warning with its place (file track, channel, tick, instruments), not a summed count
- Q: Is a change at the same tick as the channel's first note a change? → A: No; only a change at a later tick than the channel's first note start

### Session 2026-12-24 (research ruling R161, lead 2026-12-24)

- Q: What is "the role guessed ... as the import does today" in FR-001? → A: In this order: the part's role mark, then the file track's name,
  then the channel and its instrument at tick 0 (src/midi/smf.cpp, the per-channel loop of `smfToComposition`); this feature does not change it

## User Scenarios & Testing

### User Story 1 - One part per instrument (Priority: P1)

A musician imports a format 0 file with drums on channel 10, a bass on channel 2 and a piano on channel 1. The song has three parts, each named and
given a role from what it plays.

**Why this priority**: it is the acceptance line.

**Independent Test**: import a made format 0 file with three channels; count the parts and read their roles and source channels.

**Acceptance Scenarios**:

1. **Given** a format 0 file whose one track holds notes on channels 1 (piano, instrument 1), 2 (bass, instrument 34) and 10 (drums), **When** it is
   imported, **Then** the song has 3 parts, on channels 1, 2 and 10, with the roles piano, bass and drums.
2. **Given** the same file, **Then** every note of the file is in exactly one part, with its pitch, start and length unchanged.
3. **Given** the file's track is named "Song", **Then** the parts are named "Song ch1", "Song ch2" and "Song ch10".

### User Story 2 - What could not be separated is said (Priority: P1)

A musician imports a format 0 file in which channel 1 plays a piano and then, from bar 9, a string sound. The import cannot separate them by channel,
so it keeps one part and says so.

**Why this priority**: the fail text of the acceptance names a missing loss flag.

**Independent Test**: import a made file with a program change on one channel after notes have sounded; read the import report.

**Acceptance Scenarios**:

1. **Given** channel 1 changes instrument after its first note, **When** the file is imported, **Then** the report holds one warning
   `import.channel_instrument_change` naming the file track, the channel, the tick and both instruments, and the part keeps all its notes.
2. **Given** a channel that sets its instrument only before its first note (also more than once), **Then** no such warning appears.
3. **Given** any file with no mid-song instrument change, **Then** the import report is the same as before this feature.
4. **Given** a format 1 file whose one track changes instrument on its channel mid-song, **Then** the same warning appears.

### Edge Cases

- A program change back to the same instrument is not a change and is not reported.
- Several changes on one channel give one warning per change, each with its tick.
- The drum channel (10) changing drum kit is reported the same way (it is still one part).
- A channel that has only controller events and no notes still gives a part, as today, and never a warning (there is no first note).

## Requirements

### Functional Requirements

- **FR-001**: Importing a format 0 file MUST give one part per MIDI channel that has notes or controller events, each with the role guessed from its
  channel and first instrument, as the import does today.
- **FR-002**: Every note of the file MUST land in exactly one part, unchanged.
- **FR-003**: When a channel changes to a different instrument at a later tick than the start of its first note, in any file format, the import MUST add one warning
  `import.channel_instrument_change` per change, naming the file track (1-based), the channel (1-based), the tick, and the old and new instrument
  numbers (1-based, 1-128); the notes stay in that one part.
- **FR-004**: The warning MUST reach the musician in the `midigenesis_ws import` output (text and `--json`) as one line per warning with its place
  (not a summed count). Showing it in the studio's import status message is the studio window slot's split (plan §Splits) and is not part of this
  feature's acceptance.
- **FR-005**: The song made by the import MUST be the same as before this feature, byte for byte; only the report gains the new warning. Stored
  projects open and replay unchanged.

### Key Entities

- **Part**: a song track made from one (file track, channel) pair, with its role, source channel and source track.
- **Instrument change warning**: code, file track, channel, tick, old and new instrument.

## Success Criteria

- **SC-001**: A three-channel format 0 file gives 3 parts with 3 correct roles, 3 of 3.
- **SC-002**: 100% of the file's notes are found in the parts, each in one part only.
- **SC-003**: A channel with one mid-song instrument change gives exactly 1 warning; one with none gives 0.
- **SC-004**: The score made from each existing import test fixture is unchanged.

## Assumptions

- Splitting a channel by instrument change into two parts is out of scope (the AC allows "or the loss flagged"); a later id may add it.
- The test is offline and makes the files in memory; no provider call or spend.
