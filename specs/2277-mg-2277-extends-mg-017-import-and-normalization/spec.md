# Feature Specification: Correct imported notation without changing timing (extends MG-017 Import and normalization)

**Feature Branch**: `feat/r7-g029-song` (spec folder `specs/2277-mg-2277-extends-mg-017-import-and-normalization`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2277. Extends the passed MG-017 Import and normalization. AC-1: correct imported notation without changing timing @ import-preview. Test backlog.r8_004.ac01; planted fault: MG-017 behaviour reverted to its passed state. The import preview shows a MIDI file's parts before it is opened; the person may correct the notation (opening key, opening meter) the importer guessed, and no note, tempo or event time may move. The preview window is in another slot's area: this feature delivers the correction the preview applies; the window wiring is a split. New songs only; stored songs unchanged; no provider call."

## Clarifications

### Session 2026-12-22

- Q: Which opening meters may the person choose? → A: A numerator from 1 to 64 and a denominator that is a power of two up to 64 and fits the song's beat resolution; any other meter is refused.
- Q: If the person picks the key the importer already assumed, does that count as a change? → A: Yes: the key becomes declared (a confirmed key instead of an assumed one), reported as a change; picking a key that is already declared is "nothing was changed".
- Q: May a later event's bar number change when the meter is corrected? → A: Yes: the bar number follows the corrected meter; only its time position must stay the same.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fix the guessed key and meter of an imported file before opening it (Priority: P1)

A person imports a MIDI file. The file has no key signature (so the importer assumed one), or its opening time signature
is wrong (for example it says 4/4 while the music is in 3/4). In the import preview, before opening the song, the person
sets the opening key and the opening meter. The song then shows the corrected notation, and every note, every tempo
change and every later meter change, key change and section still sounds at exactly the same moment as in the file.

**Why this priority**: It is the whole acceptance (AC-1): notation can be corrected, timing cannot change.

**Independent Test**: Import a MIDI file with a known opening meter and a later meter change, apply a corrected opening
key and meter, and compare every note start, length, pitch and velocity, every tempo change and every later event time
before and after.

**Acceptance Scenarios**:

1. **Given** an imported song whose file had no key signature, **When** the person sets the opening key, **Then** the
   song carries that key as declared and nothing else changes.
2. **Given** an imported song in 3/4 whose later 4/4 change falls on a bar line of the corrected meter, **When** the
   person sets the opening meter to 6/8, **Then** the later change keeps its time position and is shown at the bar that
   now starts there, and every note keeps its start, length, pitch and velocity.
3. **Given** a correction that would place a later meter change, key change or section boundary inside a bar,
   **When** it is applied, **Then** it is refused with one plain sentence naming what would move, and the song is
   unchanged.
4. **Given** a key with an unknown scale or a tonic outside the twelve pitch classes, or a meter the song's timing
   cannot use, **When** it is applied, **Then** it is refused with a plain sentence and the song is unchanged.
5. **Given** a correction equal to the song's current notation, **When** it is applied, **Then** it is accepted with
   "nothing was changed" and the song is unchanged.

### Edge Cases

- A song with chord labels: chord labels keep their times and are reported as kept as imported.
- A correction with only a key, or only a meter: the other part is untouched.
- A stored song that is reopened is never corrected by itself: nothing runs unless the person applies a correction.
- Tempo changes are never touched by a meter correction.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to set the opening key (tonic and scale) of an imported song before it is opened.
- **FR-002**: The person MUST be able to set the opening meter (numerator and denominator) of an imported song before it is opened.
- **FR-003**: A correction MUST NOT change any note's start, length, pitch or velocity, any tempo change, or the time position of any later meter change, key change, section boundary or chord label.
- **FR-004**: Later meter changes, key changes and sections MUST be re-anchored to the bar that starts at their unchanged time position; a correction that would leave any of them inside a bar MUST be refused with the song unchanged.
- **FR-005**: Invalid keys and meters MUST be refused with one plain sentence and a stable reason code; the song is unchanged.
- **FR-006**: Every accepted correction MUST report, in plain lines, what changed and what was re-anchored.
- **FR-007**: Nothing MUST change unless a correction is applied; stored songs replay unchanged.
- **FR-008**: The test `backlog.r8_004.ac01` MUST read the song through the MG-017 importer and fail if that importer's passed behaviour (note pairing and timing) is reverted.
- **FR-009**: The opening meter MUST have a numerator from 1 to 64 and a denominator that is a power of two up to 64 and fits the song's beat resolution.
- **FR-010**: Setting the assumed key of a song whose key was not declared MUST mark it declared and count as a change.

### Key Entities

- **Notation correction**: an optional opening key and an optional opening meter.
- **Correction outcome**: applied or refused; changed or not; a reason code and sentence when refused; the list of changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of accepted corrections, every note, tempo change and later event keeps its exact time position.
- **SC-002**: 100% of refused corrections leave the song identical to before.
- **SC-003**: Each refusal names what would move or what is invalid in one sentence.
- **SC-004**: The planted importer revert makes the acceptance test fail.

## Assumptions

- The preview window that offers the correction belongs to another slot; this feature delivers the correction the
  preview applies, and the window wiring is reported as a split.
- Chord labels are kept as imported (they are not re-spelled for the new key).
- Only the opening key and opening meter are corrected; later key and meter changes are kept as imported.
- Offline: no provider call, no spending.
