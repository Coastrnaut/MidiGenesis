# Feature Specification: MG-1499 Triplet-lead and triplet-percussion variants side by side

**Feature Branch**: `feat/g017-evaluation` (spec folder `1499-mg-1499-evaluation-rhythm-musician-measure`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-1499 (AC-1): "The person can audition triplet-lead and triplet-percussion variants side by side over the straight beat. Test backlog.cap_0163.ac01_triplet_variants_side_by_side [fail: Only one variant can be heard, or both are the same.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: Which parts count as the lead when a song has several? → A: Every part with the lead role; when there is none, the first pitched part that is not bass, pad or drums.
- Q: Where does each variant start in time? → A: The passage is cut out of the song and starts at the beginning of each variant (bar 1), with the song's tempo and meter at the passage start; notes ringing past the passage end are cut at its end.
- Q: Which sound and loudness does the added triplet percussion use? → A: General MIDI maracas (key 70) on the drum channel, velocity 90 on each beat's first triplet and 64 on the other two.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear both triplet ideas one after the other (Priority: P1)

As a musician I want to hear a passage of my song twice in a row, first with the lead line moved onto triplets, then with a triplet percussion part added, both over the song's own straight beat, so I can choose which triplet feel to try without changing the song.

**Why this priority**: This is the acceptance. Hearing only one variant, or two identical variants, is the named failure.

**Independent Test**: A planted song with a straight drum beat and a lead of straight eighth notes is auditioned over 4 bars: the audition holds two parts one after the other; both are audible; the first has the lead on triplet positions and no added percussion; the second has the lead as written plus a percussion part on triplet positions; the drums in both are the song's drums; the two parts differ; the song is unchanged.

**Acceptance Scenarios**:

1. **Given** a song with a lead part and a drum part, **When** the person auditions the triplet variants over a passage, **Then** they get one audio with the triplet-lead variant first and the triplet-percussion variant second, separated by a short silence, and the start of each part is given.
2. **Given** the audition, **When** each part is examined, **Then** the drums in both parts are exactly the song's drums in that passage (the straight beat), the triplet-lead part has every lead note starting on an eighth-note-triplet position, and the triplet-percussion part has the lead as written plus one added percussion note on every eighth-note-triplet position of the passage.
3. **Given** the audition is done, **When** the song is examined, **Then** every note, track and setting of the song is as before and nothing has been written to disk.

---

### User Story 2 - See what each variant changed (Priority: P2)

As a musician I want to know how many lead notes moved and how many percussion notes were added, so I can tell what I am hearing.

**Acceptance Scenarios**:

1. **Given** an audition, **When** it is produced, **Then** it reports the passage (first bar, bar count), the number of lead notes moved, the number of lead notes dropped because two fell on the same triplet position, and the number of percussion notes added.

### Edge Cases

- A song without a lead part (no part with the lead role, or, failing that, no pitched part other than bass and pad) is refused (`audition.no_lead`).
- A song without a drum part is refused (`audition.no_beat`): there is no straight beat to hear the variants over.
- A passage outside the song, or of zero bars, is refused (`audition.bad_passage`); the default passage is the first 8 bars (fewer if the song is shorter).
- Two lead notes that land on the same triplet position: the earlier one is kept, the later is dropped and counted.
- Meters other than 4/4: triplet positions are three per beat of the bar's meter.
- Lead notes keep their pitch and velocity; a moved note keeps its length unless it would overlap the next lead note, in which case it ends where that note starts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The triplet-lead variant is a copy of the passage in which each lead note's start moves to the nearest eighth-note-triplet position (beat start, one third or two thirds of the beat, or the next beat's start when that is nearer; ties go to the earlier position; a note moved to the passage end is dropped and counted), keeping pitch and velocity.
- **FR-002**: The triplet-percussion variant is a copy of the passage, unchanged, plus one added percussion part (maracas, drum channel) sounding one note on every eighth-note-triplet position of the passage, velocity 90 on the first triplet of each beat and 64 on the others.
- **FR-003**: Both variants contain the song's drum part(s) unchanged in the passage (the straight beat).
- **FR-004**: The audition is rendered with the built-in offline synthesizer, following the song's mute and solo settings as the other offline previews do, as one audio: the triplet-lead variant, a silence of one second, then the triplet-percussion variant; the start time of each part in the audio is reported.
- **FR-008**: Each variant holds only the passage, moved to start at bar 1, with the song's tempo and meter at the passage start; notes are cut at the passage end. Lead parts are the parts with the lead role, else the first pitched part that is not bass, pad or drums.
- **FR-005**: Both variants are also available as songs (without rendering) so other surfaces can play them with their own player.
- **FR-006**: The song is only read; nothing is written to disk.
- **FR-007**: Refusals: `audition.no_lead`, `audition.no_beat`, `audition.bad_passage`; render errors are passed on with their own code.

### Key Entities

- **Passage**: first bar and bar count.
- **Triplet audition**: the two variant songs, the audio, the start time of each part, the counts (moved, dropped, added).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song, both parts of the audio peak above -40 dBFS (both heard) and the two parts' audio differ.
- **SC-002**: 100% of lead notes in the triplet-lead variant start on triplet positions; the triplet-percussion variant adds exactly 3 notes per beat of the passage.
- **SC-003**: The drums in both variants equal the song's drums in the passage (100%); the song is unchanged after the audition.
- **SC-004**: The test `backlog.cap_0163.ac01_triplet_variants_side_by_side` passes.

## Assumptions

- "Side by side" for audio means one after the other in a single audition, the usual way to compare two takes; a simultaneous mix would mask the difference.
- The added percussion uses a General MIDI shaker-type sound on the drum channel; the built-in oscillator synthesizer is the audition sound, as for the other offline previews.
- Delivery is a Qt-free core function with its test; studio buttons and CLI options are not part of this feature.
