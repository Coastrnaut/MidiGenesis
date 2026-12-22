# Feature Specification: Correct an imported song's notation without changing its timing (extends MG-017)

**Feature Branch**: `feat/r7-g028-song` (no own branch; spec folder `specs/2277-mg-2277-extends-mg-017-import-and-normalization`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2277, a rule-8 addition to the passed MG-017 (Import and normalization), source R8-004, group R7-G028.
AC-1: "correct imported notation without changing timing @ import-preview". Test `backlog.r8_004.ac01`, failing when
MG-017 behaviour is reverted.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default, not an owner approval.

- Q: When the opening meter is corrected, do later meter changes, key changes and sections keep their bar numbers or their time positions? → A: Their time positions. Each is re-anchored to the bar that starts at the same tick under the corrected meter; when that tick is not a bar start, the correction is refused.
- Q: Does a key correction also change later key changes? → A: No. Only the opening key is corrected; later key changes stay as imported.
- Q: Are chord labels rewritten when the key changes? → A: No. Chord events are kept exactly as imported; the outcome notes that their Roman labels follow the import.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fix a wrong key or meter before opening an imported file (Priority: P1)

MIDI files often carry a wrong or missing key signature or an opening meter that does not match the music. Before the
imported song is opened, the person corrects its key and its opening meter. The music must sound and line up exactly as
in the file: no note, tempo change or marked position may move.

**Why this priority**: notation errors make every bar number, chord label and key-aware tool wrong, but a "fix" that
shifts notes would damage the music.

**Independent Test**: import MIDI bytes with a wrong key and meter, apply a correction, and compare every note, tempo
change and marked position with the import.

**Acceptance Scenarios**:

1. **Given** an imported song with a wrong key, **When** the person sets the correct key, **Then** the song's key is the
   new key, it is marked as declared, and every note (start, length, pitch, velocity, track) and every tempo change is
   unchanged.
2. **Given** an imported song whose opening meter is wrong and that has no later bar-anchored items, **When** the person
   sets the correct opening meter, **Then** the meter is the new one and every note and tempo change is unchanged.
3. **Given** an imported song with a later meter change, key change or section, **When** a meter correction would move
   any of them in time, **Then** the correction is refused with one plain sentence naming what would move, and the song is
   unchanged.
4. **Given** a correction that changes nothing, **When** it is applied, **Then** the song is unchanged and the outcome says
   so.

### Edge Cases

- A song with no key in the file (key not declared): a key correction declares it.
- A meter correction whose new bar length divides the old positions exactly keeps later items in place and is allowed.
- An invalid key (unknown scale, tonic outside 0..11) or meter (denominator not a power of two, numerator outside 1..64):
  refused with a plain reason, nothing changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to correct an imported song's key (tonic and scale) and opening meter before it is
  opened.
- **FR-002**: A correction MUST NOT change any note's start, length, pitch, velocity or track, nor any tempo change.
- **FR-003**: A correction MUST NOT move the time position of any later meter change, key change or section: each is
  re-anchored to the bar that starts at the same tick under the corrected meter; when that tick is not a bar start the
  correction is refused with a plain reason naming the item and changes nothing.
- **FR-007**: A key correction changes only the opening key (and marks it declared); later key changes and chord events
  stay as imported.
- **FR-004**: Invalid corrections MUST be refused with a plain reason and change nothing.
- **FR-005**: Nothing changes unless the person applies a correction; songs stored before this feature replay unchanged.
- **FR-006**: The acceptance test MUST fail when the MG-017 import behaviour it relies on is reverted (planted control).

### Key Entities

- **Notation correction**: an optional key and an optional opening meter.
- **Correction outcome**: applied or not, what changed, and the reason when refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After an applied correction, 100% of notes and tempo changes equal the import.
- **SC-002**: 100% of corrections that would move a marked position are refused with the song unchanged.
- **SC-003**: The corrected key and meter are the song's key and meter in 100% of applied corrections.
- **SC-004**: The test fails on a planted revert.

## Assumptions

- The import preview (MG-2995) is where the correction is offered; this feature provides the correction and its
  outcome, the studio dialog wiring is a later step owned by the studio window.
- Chord events are tick-anchored, so they never move.
- Offline, Qt-free core; the test builds its own MIDI bytes and uses the existing MIDI reader.
