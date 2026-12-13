# Feature Specification: Repeated channels in song plans

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3546: a song plan may ask for repeated MIDI channels with one line, so that a song for a DAW can be planned with more than 15 melodic tracks. Every older plan
gives the same song, byte for byte.

The owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file ... i also need the midis to have more channels".

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How is the line written? → A: `CHANNELS REPEAT`, after the title and before the tracks, at most once. CHANNELS is no reserved word, so older plans may use it as a name.
- Q: Are channels repeated from the first track on? → A: No. Free channels are used up first, so a plan with up to 15 melodic tracks sounds right on one synthesizer too.
- Q: What about tracks that name their channel? → A: They keep it, as today, and the channel counts as used.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan a song with 30 layers (Priority: P1)

The musician, or the AI that writes the plan, asks for repeated channels in the head of the plan and then writes as many tracks as the song needs.

**Why this priority**: without it a plan ends at 15 melodic tracks, and layers would have to be made in a second file.

**Independent Test**: compile one plan with 30 melodic tracks with and without the line.

**Acceptance Scenarios**:

1. **Given** a plan with the line and 30 melodic tracks, **When** it is compiled, **Then** the song has 30 tracks, none of them melodic on channel 10.
2. **Given** the same plan without the line, **When** it is checked, **Then** it is refused as before, and the hint names the line.
3. **Given** a plan with the line and up to 15 melodic tracks, **When** it is compiled, **Then** every track has a channel of its own and the notes are the same as without the line.

### User Story 2 - Build a layered song from eight bars (Priority: P2)

The section plan of "song from source" may ask for the same, when the eight bars already have many tracks.

**Why this priority**: the source of a layered song is often a layered loop.

**Independent Test**: build a song from a source with 15 melodic tracks and a plan that adds another part, with and without the request.

**Acceptance Scenarios**:

1. **Given** a source with 15 melodic tracks and a plan that adds a lead, **When** the plan asks for repeated channels, **Then** the song is built and the source tracks keep their channels.
2. **Given** the same plan without the request, **When** the song is built, **Then** it is refused as before.

### Edge Cases

- A track with a channel of its own in the plan: it keeps it; repeated channels are given to the other tracks only.
- A word other than REPEAT, or the line twice: refused with the place in the plan.
- A track, section or theme named CHANNELS in an older plan: still allowed, the word is not reserved.
- A single synthesizer plays the file: tracks on one channel share the sound that was chosen last. One warning says that the file is for a DAW.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A song plan MUST be able to ask for repeated channels with one optional line in its head, and in its JSON form with one optional field.
- **FR-002**: With the request, melodic tracks without a channel of their own MUST first get the free channels, and after the last free one the 15 melodic channels in turn; never channel 10.
- **FR-003**: With the request and repeated channels there MUST be exactly one warning about it, in place of one warning for each shared channel that the program itself gave.
- **FR-004**: Without the request nothing MUST change: accepted plans, refused plans, messages except the hint of FR-006, and the bytes of every compiled song.
- **FR-005**: The line MUST be kept when a plan is formatted or converted between its text and JSON forms, and written only when the plan has it.
- **FR-006**: The refusal of a plan with too many melodic tracks MUST name the line.
- **FR-007**: The section plan of "song from source" MUST accept the same request with the same rule; source tracks keep their channels.
- **FR-008**: The published description of the language MUST count as a new revision, and the recorded plans of older revisions MUST keep their recorded results.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A plan with 30 melodic tracks and the line gives a song with 30 melodic tracks.
- **SC-002**: All recorded plans of older language revisions give their recorded files, 100 percent byte for byte.

## Assumptions

- A DAW plays each track with its own instrument, so shared channels do no harm there. Nothing about a particular DAW is claimed or tested.
- The song generator that starts from a preset (`generate`) has a fixed, small set of parts and stays at 15 melodic tracks.

## Relation to other features

| Feature | Boundary |
|---|---|
| MG-3540 lane export | Repeats channels in the exported file on its own; it does not need this line. |
| MG-3544 live preview | One synthesizer stays at 16 channels; not part of this feature. |
