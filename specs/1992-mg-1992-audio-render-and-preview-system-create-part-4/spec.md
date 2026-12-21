# Feature Specification: Tracks on one MIDI channel each keep their own sound

**Feature Branch**: `feat/g-audio-export`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1992 (part 4 of CAP-0421), AC-4: "Tracks sharing a MIDI channel each sound with their own program. Test
audio.shared_channel_programs [fail: The second track plays the first track's program.]"

## Clarifications

### Session 2026-12-20

- Q: MG-3544 gave disturbing parts their own channel in the SoundFont render. What is left for this id? → A: The promise itself for both renderers, note by note, in one named test; code changes only where that test finds a gap. The report says which.
- Q: Is the exported MIDI file part of it? → A: No; only what the product renders as sound.
- Q: How is the active instrument of a note known in the test? → A: From the instrument last set on the channel where the note starts, recorded by a stand-in synthesizer; for the built-in set, by comparing the mix with the sum of the parts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every part is heard with its own instrument (Priority: P1)

A musician has a song in which two parts, a piano and a violin, are set to the same MIDI channel. When the studio plays
or renders the song as audio, the piano part sounds as a piano and the violin part as a violin, in every bar, although
a plain MIDI player would give both the instrument that was chosen last.

**Why this priority**: one wrong instrument makes the whole render useless for judging the arrangement.

**Independent Test**: render a song with two parts of different instruments on one channel and look up, for every note
that starts, which instrument is active where that note is played.

**Acceptance Scenarios**:

1. **Given** two parts with different instruments on one channel whose notes alternate and overlap, **When** the song is
   rendered with a SoundFont synthesizer, **Then** every note of each part starts while that part's own instrument is
   active for it.
2. **Given** the same song, **When** it is rendered with the built-in instrument set, **Then** the mix is the sum of the
   two parts rendered alone, each with its own instrument.
3. **Given** one of the parts changes its instrument in the middle of the song, **When** it is rendered, **Then** only
   that part changes, from that place on.
4. **Given** two drum parts with different kits on the drum channel, **When** rendered, **Then** each keeps its kit.

### Edge Cases

- A part that changes its instrument at the moment one of its notes starts: the note has the new instrument.
- Parts with the same instrument on one channel stay together; nothing changes for them.
- A part without notes does not give its instrument to a part that plays.
- A muted part does not influence the instrument of the parts that are heard.
- More different sounds than the synthesizer has channels: the render is refused with a reason, never played wrong.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When parts of a song share a MIDI channel, a render MUST play each note with the instrument its own part
  has at that time.
- **FR-002**: This MUST hold for both renderers of the product: the built-in instrument set and a SoundFont synthesizer.
- **FR-003**: It MUST hold for overlapping and alternating notes, for instrument changes inside a part and for drum kits
  on the drum channel.
- **FR-004**: Parts without notes and muted parts MUST NOT change the instrument of parts that are heard.
- **FR-005**: A song whose parts already have separate channels or equal instruments MUST render exactly as before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test songs, 100% of the notes start with their own part's instrument
  (`audio.shared_channel_programs`).
- **SC-002**: With the rule "one instrument per shared channel" put back, that test fails and names the first wrong
  note.
- **SC-003**: The existing render tests pass unchanged.

## Assumptions

- MG-3544 already gives parts that would disturb each other channels of their own in the SoundFont renderer, and the
  built-in set plays part by part. This id adds the acceptance test for the promise and repairs what it finds.
- The exported MIDI file is out of scope: its channel plan is MG-3582 and a plain player may still use one instrument
  per channel, which the studio reports.
- The SoundFont synthesizer is replaced in tests by a recording stand-in; no SoundFont or sound file is needed or kept.
