# Feature Specification: Sound cues in the piano roll

**Feature Branch**: `feat/g-musician-tools`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2218 (CAP-0577): "For keyboard and screen-reader users, the piano roll can play short sound cues (earcons) that tell
apart moving onto a note, a rest and a locked region, and the cues can be turned off."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: The note cursor only stops on notes. How can a musician move onto a rest? → A: A listening position steps through time, one grid
  step or beat at a time, and stops on rests and locked places too.
- Q: Are the cues on or off at first? → A: Off. Nobody hears a new sound without asking for it.
- Q: What if a cue would sound together with the music? → A: It is left out; the text still appears.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear where I am (Priority: P1)

A musician who works with the keyboard, with or without a screen reader, switches the sound cues on and steps along the active
track. Each step plays one short cue: one for a note, another for a rest, a third for a place that is locked. The musician knows
what is there before the screen reader has finished speaking.

**Why this priority**: this is the capability that is missing today.

**Independent Test**: a track with a note, an empty beat and a locked bar; step over the three places and compare the cues.

**Acceptance Scenarios**:

1. **Given** the cues are on, **When** the position moves onto a note of the active track, **Then** the note cue plays.
2. **Given** the cues are on, **When** the position moves onto a step without a sounding note, **Then** the rest cue plays.
3. **Given** the cues are on, **When** the position moves onto a step that is protected by a lock, **Then** the locked cue plays,
   whether or not a note is there.
4. **Given** the note cursor moves from note to note with the existing keys, **When** the cues are on, **Then** the cue for the new
   place plays as well.

### User Story 2 - Turn the cues off (Priority: P1)

A musician does not want the cues, or only now and then. One command switches them, and the choice is remembered.

**Why this priority**: the acceptance asks for it; sound that cannot be stopped would keep people out.

**Independent Test**: switch off, step, and count the cues; start the studio again and read the choice.

**Acceptance Scenarios**:

1. **Given** the cues are off, **When** the position moves, **Then** nothing is played and the text about the place still appears.
2. **Given** the cues were switched on, **When** the studio is started again, **Then** they are on.
3. **Given** a studio that never had a choice, **When** it starts, **Then** the cues are off.

### Edge Cases

- While the song or a preview is playing no cue is played, so that a cue is never mistaken for the music.
- Before the first bar and after the end of the song the position does not move and no cue plays; the text says so.
- No active track or no song: nothing moves, nothing plays, the text says why.
- Several quick steps: the newest cue replaces the one that is sounding.
- No sound device: the step and its text work; only the sound is missing.
- A stored lock list that cannot be read counts as locked everywhere, as in the rest of the studio.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The layered piano roll MUST offer two keys that move a listening position on the active track one step forward (N) or
  back (Shift+N). A step is one grid step when snapping is on, else one beat.
- **FR-002**: Each move of the listening position or of the note cursor MUST be classed as exactly one of: locked, note, rest.
  Locked wins over note, note wins over rest.
- **FR-003**: Locked MUST cover a locked track, a locked note, a region lock on the active track that protects notes, and a locked
  section.
- **FR-004**: The three cues MUST differ in rhythm or number of tones and not only in pitch, and none may last longer than 0.25 s.
- **FR-005**: Each move MUST also say the place and its class as text that a screen reader can read, with cues on or off.
- **FR-006**: A checkable View menu command "Piano roll sound cues" MUST switch the cues. Its choice MUST be stored per user, and
  the cues MUST be off until they are switched on.
- **FR-007**: A cue MUST NOT play while the song or a preview is playing, and MUST NOT change the play position, the loaded audio,
  the song or its undo history.
- **FR-008**: The cues MUST use the sound output the studio already has. No sound file is added.

### Key Entities

- **Place**: a time range of one step on one track, with its class (locked, note, rest).
- **Cue**: a short sound, one per class.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a track with one note, one empty beat and one locked bar, three different cues are played, one per place.
- **SC-002**: With the cues off, the same walk plays none.
- **SC-003**: If one cue is used for every class, or no cue exists, the test fails.
- **SC-004**: Song, undo history and play position are the same before and after the walk.

## Assumptions

- "Piano roll" is the layered roll of the studio. The older single-track roll keeps its keys and stays without cues.
- "Off until switched on" keeps the studio as it is for everybody else.
- Hearing whether the cues are pleasant needs a person and is not claimed here.
- Offline; no provider is contacted.
