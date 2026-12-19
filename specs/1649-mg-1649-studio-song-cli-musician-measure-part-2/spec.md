# Feature Specification: Dead-section findings that ignore a lead gap under playing accompaniment

**Feature Branch**: `feat/w1-g023-studio-song-cli`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1649 AC-2: A gap in the lead while the accompaniment plays is not reported as a dead section. Test
`backlog.cap_0234.ac02_lead_gap_not_dead_section` [fail: The gap is reported as dead.]

## Clarifications

### Session 2026-12-18

Resolved by the agent with documented defaults (never asked; reversible).

- Q: Do drum and percussion parts keep a bar alive? → A: Yes. Any part that sounds, drums included, means the bar is not
  dead; a song with only a drum groove under a resting melody is playing.
- Q: What is the smallest dead section? → A: One whole bar; shorter silences are breaks and are not reported.
- Q: Are empty bars at the very start reported? → A: Yes, from bar 1; bars after the last sounding note are the end of the
  song and are not reported.
- Q: Does a muted part keep a bar alive? → A: No; a muted part does not sound. A soloed part does not change this (solo is
  a listening setting, not part of the song).
- Q: Where does the list go? → A: The command prints the located findings in the shared findings form
  (`midigenesis.findings/1` counts and findings) plus the number of bars examined.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the bars where nothing sounds (Priority: P1)

A musician asks which parts of a song are dead: bars where no part sounds at all. The answer is a list of located
findings, one per run of silent bars, each with its bars, position, section label and length. A bar where the melody
rests but the drums, bass or chords still play is not dead and is not listed.

**Why this priority**: a song with an accidental hole in every part sounds broken, while a melody rest over a playing
band is ordinary writing; a check that confuses the two sends the musician after false problems.

**Independent Test**: a planted song has a lead that rests for two bars while bass and drums keep playing, and a later
two-bar span where every part stops; the findings list the later span only.

**Acceptance Scenarios**:

1. **Given** a song whose lead rests for whole bars while any other part sounds, **When** dead sections are listed,
   **Then** no finding covers those bars.
2. **Given** a song where every part is silent for one or more whole bars, **When** dead sections are listed, **Then**
   one finding covers each run of such bars, with its first bar, bar count, start and end ticks, position and section.
3. **Given** a song with no silent bar, **When** dead sections are listed, **Then** the list is empty and the outcome says
   so.

### Edge Cases

- A note held across a bar line sounds in the next bar too: the bar is not dead.
- A muted part does not sound: its notes do not keep a bar alive.
- Silent bars before the first note are reported (an empty start is heard as a gap); silence after the last note ends is
  the end of the song and is not reported.
- A part with notes of velocity 0 does not sound in those notes.
- An empty song has no bars and no findings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command line MUST offer a read-only command that lists the dead sections of a song.
- **FR-002**: A bar is dead only when no note of any part that is not muted, with velocity above 0, sounds during any
  part of the bar (a note sounds from its start until its start plus its duration).
- **FR-003**: Each run of consecutive dead bars MUST be one finding with code `song.dead_section`, advisory severity,
  status `violated`, and a song-wide location (first bar, start and end ticks, bar.beat.tick position, section label when
  a section holds the start) plus the bar count.
- **FR-004**: Bars from the start of the song to the bar that holds the last sounding tick (the end of the last sounding
  note minus one tick, so a note ending on a bar line does not add the empty bar after it) are examined; later bars are
  not.
- **FR-005**: A gap in one part, the lead included, MUST NOT produce a finding while any other part sounds in that bar.
- **FR-008**: The result MUST use the shared findings form (schema, counts, findings) and also state the bars examined.
- **FR-006**: The command MUST change nothing and contact nothing; the same song gives the same bytes.
- **FR-007**: Any request parameter other than `branch` MUST be refused with exit 2 (`studio.usage.params`).

### Key Entities

- **Dead section**: a run of whole bars in which no part sounds; reported as a located finding.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted song, 0 findings cover the two bars where only the lead rests.
- **SC-002**: The planted two-bar full stop gives exactly 1 finding with 2 bars at the right first bar.
- **SC-003**: A held note across the bar line and a muted part give the expected results (alive and not alive).

## Assumptions

- A whole bar is the unit: a silence shorter than a bar (a rest of a beat across all parts) is a break, not a dead
  section, and is not reported.
- The finding describes the notes; it is advisory and makes no quality claim (a planned stop-time break is still listed,
  and the musician decides).
- Bars follow the song's metre map.
