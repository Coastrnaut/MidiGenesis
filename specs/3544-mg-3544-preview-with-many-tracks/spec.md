# Feature Specification: Preview with more than 16 tracks

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3544: the app's own playback and WAV preview sound right with 26 tracks: drums on channel 10, every pitched track with its own instrument, no clipping; the interface
says when a track has no sound of its own.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where is the fault? → A: Only in the SoundFont player. The built-in oscillator already plays each track by itself.
- Q: Does a song that sounds right today change? → A: No. A track keeps its channel unless another track there would change its sound; songs without such tracks are rendered as before.
- Q: When do two tracks disturb each other? → A: When their programs differ, or when both carry controllers, bends or program changes. One pedal track for two hands with the same program
  keeps working as the MIDI file means it.
- Q: How is clipping avoided? → A: One factor for the whole mix, only when tracks were moved and the mix is too loud. The balance between the tracks stays.
- Q: Where can a track still lack its own sound? → A: In the exported MIDI file, when one synthesizer with 16 channels plays it. The sentence of MG-3546 amendment 001 says that.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear a layered song in the app (Priority: P1)

The musician opens a song with 26 tracks, presses play with the own SoundFont, and hears every track with its own instrument.

**Why this priority**: today the program set last on a channel wins, so guitars sound as pads and the preview misleads.

**Independent Test**: render a made-up song with 26 tracks on repeated channels through the recorded player table.

**Acceptance Scenarios**:

1. **Given** 24 pitched tracks on 15 repeated channels with 24 different programs and two drum tracks, **When** the song is rendered, **Then** each pitched track's notes are played on a channel that has
   only its program, and the drums on the drum channel.
2. **Given** a song in which every track has a channel of its own, **When** it is rendered, **Then** one player is used, on the same channels and with the same samples as before.
3. **Given** two tracks with the same program on one channel, only one of them with a pedal, **When** the song is rendered, **Then** both stay on that channel.

### User Story 2 - A loud mix stays clean (Priority: P2)

**Why this priority**: more players add up to a higher level.

**Independent Test**: render many loud tracks at once and read the highest sample.

**Acceptance Scenarios**:

1. **Given** 26 tracks that sound together, **When** they are rendered, **Then** no sample reaches full scale and the relation of the tracks to each other stays.

### Edge Cases

- Muted and solo tracks: as before; a muted track takes no channel away.
- A track without notes: keeps its channel, so that its controllers still act there.
- Two drum tracks with different kits: the second is played by a second player on its drum channel.
- The SoundFont cannot be loaded for a second player: the render is refused with the same message as for the first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A render with a SoundFont MUST play each heard track with its own program, controllers and bends.
- **FR-002**: A song without tracks that disturb each other MUST give the same samples as before.
- **FR-003**: Drum tracks MUST be played on the drum channel.
- **FR-004**: A mix with moved tracks MUST stay below full scale by one factor for all samples.
- **FR-005**: Playback, WAV preview, listening render, guided export and level meters MUST use the same rule.
- **FR-006**: No network, no download, no new setting.

## Success Criteria *(mandatory)*

- **SC-001**: With 26 tracks, 26 of 26 play with their own program.
- **SC-002**: For songs with one track on each channel, 0 samples differ from the render before this feature.
- **SC-003**: The highest sample of the 26 track render is below 1.0.

## Assumptions

- The person's SoundFont is loaded once for each player needed: two for up to 30 pitched tracks.
- Real SoundFonts are checked by ear by the owner; no listening result is claimed here.
