# Feature Specification: An expectation explanation that names only what the model reads

**Feature Branch**: `feat/w1-g023-studio-song-cli`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1647 AC-1: The expectation explanation names only inputs that the expectation model actually uses, and a
planted extra input never appears in it. Test `backlog.cap_0233.ac01_expectation_explanation_only_model_inputs` [fail:
The explanation lists a feature the model does not read.]

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: What is the command called and where does the song come from? → A: `studio melody expectancy`, reading the song like the
  other read-only studio commands (`--input FILE` or `--project DIR`), in both programs that host the studio family.
- Q: Which track is "the lead track"? → A: The first track whose role is lead; without one, the first pitched track that is
  not drums or percussion. `--track N` (a track index, from 0) overrides it and must name a pitched track.
- Q: How is an absent input shown? → A: As `null` under its own name, so the list of names is the same on every note.
- Q: Is the output limited in size? → A: No limit beyond the song's own notes; the command is read-only and offline.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See why a melody note is expected or surprising (Priority: P1)

A musician asks the studio command line how expected each note of a song's melody is. For every scored note the answer
gives the score, its parts, and the inputs the score was computed from. The musician can trust that list: changing
anything that is not on it never changes the explanation.

**Why this priority**: an explanation that names inputs the model never reads (loudness, length, instrument, timing)
sends the musician to change the wrong thing.

**Independent Test**: explain a melody; plant changes to note loudness, length, instrument, channel and an extra
accompaniment part; the explanation, including its list of inputs, does not change. Change one pitch the model reads; the
explanation changes.

**Acceptance Scenarios**:

1. **Given** a song with a melody, **When** the musician asks for the expectation explanation, **Then** each scored note
   lists exactly the model's inputs (the pitch before the previous note, the previous pitch and the note's own pitch),
   the four parts of the score and the total, and nothing else as an input.
2. **Given** the same song with planted changes to loudness, note length, instrument, channel and an extra
   accompaniment track, **When** the explanation is asked for again, **Then** it is byte-identical to the first.
3. **Given** a request that names an extra input (for example a loudness weight), **When** it is sent, **Then** it is
   refused as a usage error and no explanation is printed.
4. **Given** the song with one melody pitch changed, **When** the explanation is asked for, **Then** the scores of that
   note and of the next two notes change, so the listed inputs are really read.

### Edge Cases

- A melody of one note: no note can be scored; the answer lists no scored notes and says why.
- The second note has no pitch before the previous one: its inputs list that input as `null`, and the total equals the
  proximity part, as the model defines.
- Two melody notes start together: the higher one is the melody note.
- A song without a pitched track: refused as a usage error naming the missing melody.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command line MUST offer a read-only command that explains the melodic expectancy of every note of
  one melody track (`studio melody expectancy`; chosen with `--track N`; by default the first lead-role track, else the
  first pitched track that is not drums or percussion).
- **FR-002**: Each scored note MUST give its position (tick, bar.beat.tick), its pitch, its `inputs` (exactly the inputs
  the model reads, by name and value), the four parts of the score and the total.
- **FR-003**: The answer MUST carry one song-wide `model_inputs` list, taken from the same definition the model uses, so
  the two cannot drift; every note's `inputs` names only members of that list.
- **FR-004**: Loudness, note length, instrument, channel and other tracks MUST NOT change the explanation. Start times
  only locate a note (its tick and position are reported beside it); they are not model inputs, and with the order of
  the notes kept they change no input, part or total.
- **FR-005**: A request parameter that is not part of the command's catalogue (a planted extra input) MUST be refused with
  exit 2 before anything is read.
- **FR-006**: The command MUST make no change to the song or workspace and contact nothing.

### Key Entities

- **Expectation explanation**: per scored note: position, pitch, inputs, parts (proximity, registral direction,
  intervallic difference, registral return), total.
- **Model inputs**: the fixed, named list of what the expectancy model reads.

## Success Criteria *(mandatory)*

- **SC-001**: In the acceptance test, 0 names outside the model's list appear among the inputs of any note.
- **SC-002**: With 5 kinds of planted change (loudness, length, instrument, channel, extra track) the explanation is
  byte-identical in 5 of 5 cases.
- **SC-003**: A changed melody pitch changes the explanation (1 of 1).

## Assumptions

- The expectancy model is the existing MG-225 model (four parts, fixed weights); this feature explains it and does not
  change it.
- The melody of a polyphonic track is its highest note at each start time.
- The explanation is a model estimate, not a perceptual measurement, and says so in a `note` field.
