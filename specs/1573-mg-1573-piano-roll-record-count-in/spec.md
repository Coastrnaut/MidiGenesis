# Feature Specification: Record with a count-in

**Feature Branch**: `feat/g-pianoroll`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1573 (CAP-0204; actor musician; artifact piano roll; "persist", part 4 of 4). AC-1: Recording with a
count-in plays click and drums during the count-in, starts the take after it, places each played note within one grid
step, and exports with no click notes. Test `backlog.cap_0204.ac01_record_with_count_in` (fail: the take starts during
the count-in, or click notes end up in the take or export).

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Which sounds does the count-in use? → A: General MIDI percussion on channel 10: high wood block (76) on the first beat of each bar, low wood block (77) on the other beats, velocity 100/80; drums add bass drum (36) on beat 1 and closed hi-hat (42) on every eighth note.
- Q: When does the take clock start? → A: At the input clock time when recording was started plus the count-in length; a note whose note-on comes before that is dropped, as is its note-off.
- Q: Where is the count-in chosen? → A: In the Transport menu ("Count-in: off / 1 bar / 2 bars" and "Count-in drums"); default off (0 bars), drums off, so recording without a chosen count-in starts at once exactly as before.
- Q: What does "within one grid step" measure? → A: The distance between a note's recorded start and the beat it was played on, with the grid a sixteenth note; human timing error up to 20 ms is in range.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Count in, then record (Priority: P1)

A musician arms a track and starts recording with a count-in. The studio plays one or two bars of click (and, when
chosen, a simple drum pattern) on the MIDI output, then the take starts at the record position. Notes played during
the count-in are not recorded. The notes played after it land where they were played, and the click never becomes part
of the song or its exported file.

**Why this priority**: without a count-in a musician cannot come in on the first beat.

**Independent Test**: record a planted take with a one-bar count-in: notes during the count-in, then notes on the
beats after it; check the kept take, the song and the exported file.

**Acceptance Scenarios**:

1. **Given** a count-in of 1 bar in 4/4 at 120 BPM, **When** recording starts, **Then** 4 clicks (the first accented)
   are scheduled over the first 2 seconds and the take starts at the record position after them.
2. **Given** the drums option, **When** recording starts, **Then** the count-in also has a kick on beat 1 and hi-hats on
   every eighth, and still no note of it is in the song.
3. **Given** a note played during the count-in, **When** the take is kept, **Then** it is not in the take.
4. **Given** notes played on the beats after the count-in (with up to 20 ms of human timing error), **When** the take
   is kept, **Then** each lands within one grid step (a sixteenth) of the beat it was played on.
5. **Given** the kept take, **When** the song is exported to a MIDI file, **Then** the file holds exactly the song's
   notes: no click or count-in drum note.

### Edge Cases

- Count-in off (0 bars): recording starts at once, exactly as before.
- A note held from the count-in into the take: it is not recorded (it began before the take).
- No MIDI output chosen: the count-in still waits its length; the status says the click could not be played.
- Stopping during the count-in: no take is kept ("Recording stopped during the count-in"), and the click stops.
- The meter and tempo at the record position set the count-in length (for example 3 clicks in 3/4).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The musician MUST be able to choose a count-in of 0, 1 or 2 bars, and whether it plays drums as well as
  the click; the choice lasts for the session (not stored in the song); default off (0 bars), drums off, so recording without a chosen count-in starts at once exactly as before.
- **FR-002**: With a count-in, starting a recording MUST schedule the click (one per beat, first beat accented) and,
  when chosen, the drum pattern for the count-in length, on the MIDI output only.
- **FR-003**: The take MUST start after the count-in, at the record position; notes begun during the count-in MUST be
  dropped.
- **FR-004**: Recorded notes MUST be placed on the song's tempo map from the record position, each within one grid step
  of when it was played.
- **FR-005**: Click and count-in drum notes MUST never be written into the song, the take or any export.
- **FR-006**: The status MUST say when the count-in runs ("Count-in: 1 bar") and when the take starts.

### Key Entities

- **Count-in settings**: bars (0..2), drums on/off.
- **Count-in plan**: the click and drum notes for playback, and the count-in length in time; playback only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance check, 0 notes played during the count-in are kept, and 100% of the notes played after
  it land within one sixteenth of their beat.
- **SC-002**: The exported file of the song after the take has exactly the song's notes (0 click notes).

## Assumptions

- The click plays on the MIDI output the musician chose (percussion channel 10); audio rendering is unchanged.
- Count-in timing uses the tempo and meter at the record position.
