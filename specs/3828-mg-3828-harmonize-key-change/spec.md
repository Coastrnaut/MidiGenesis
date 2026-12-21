# Feature Specification: Harmonize a melody whose key changes (MG-3828)

**Feature Branch**: `feat/g-engines-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3828: "The harmonize command on a song with a key change". Predecessor MG-1469 (the command `midigenesis harmonize`).

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: May a chord of the old key sound past the change when the new key has it too? → A: No. Every chord ends at the change; a shared chord is written again at that bar.
- Q: How does the first stretch end? → A: As a short song in its own key: its final chord is preferred, never forced.
- Q: Does the result need a version choice for songs harmonized before? → A: No. The command writes its chords into the file; nothing harmonizes a stored song again. The ledger asks for the change, and songs without a key change keep their output.
- Q: Does the accompaniment command change too? → A: No, it is out of scope and is reported as follow-up.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The chords follow the key change (Priority: P1)

A musician has a melody that starts in C major and moves up to Eb major for the last chorus. They ask `midigenesis harmonize` for
chords. From the bar where the key changes, the chords belong to Eb major.

**Why this priority**: today every chord comes from the first key, so the chords after the change clash with the melody.

**Independent Test**: harmonize a melody whose key changes at bar 5 and compare each chord with the chords of the key that holds there.

**Acceptance Scenarios**:

1. **Given** a song whose key changes at bar N inside the melody, **When** the melody is harmonized, **Then** every chord that starts before bar N is a chord of the first key and every chord from bar N on is a chord of the new key, and no chord sounds across bar N.
2. **Given** a song whose key changed before the melody enters, **When** the melody is harmonized, **Then** all its chords are of the key that holds in the melody's bars.
3. **Given** the summary of the command for a song whose key changes in the melody's bars, **When** the person reads it, **Then** it says from which bar which key was used.

---

### User Story 2 - Songs without a key change stay as they were (Priority: P1)

**Why this priority**: stored results and repeated runs must not move.

**Independent Test**: compare the chords and notes for a song without a key change with the ones made by the one-key harmonizer.

**Acceptance Scenarios**:

1. **Given** a song without a key change, **When** it is harmonized, **Then** chords, notes and summary are byte for byte the ones of before.
2. **Given** a song whose listed key changes name the key that already holds, or lie after the melody's last bar, **When** it is harmonized, **Then** the result is the one of the song without those changes.

### Edge Cases

- Several key changes in one melody: each takes effect at its bar.
- Two changes at one bar: the one listed last holds.
- A change of mode only (C major to C minor): the chords change to those of the minor key.
- The song declares no first key but has a later key change: the existing note names the assumed first key, and the later key is used from its bar.
- A new key whose scale is unknown: the call is refused with the existing code for an unknown key, and the song is not changed.
- A melody note played slightly early for the bar of the change counts for that bar, as at every bar line.
- Locked chords, sections and regions keep their chords, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Harmonizing MUST take the chords of each melody bar from the vocabulary of the key that holds in that bar: the chords that the chosen grammar names, spelled in that key.
- **FR-002**: No written chord MUST last across a bar where the key changes.
- **FR-003**: A song in which one key holds in all of the melody's bars, and that key is the song's first key, MUST give the same chords, notes and summary as before.
- **FR-004**: The command MUST name each key and the bar from which it was used when more than one key was used, or when the one used is not the song's first key.
- **FR-005**: The tool that proposes the same chords for an AI MUST give the same chords as the command and MUST tell the same key changes in its note.
- **FR-006**: The counts in the summary (spans, strong notes, chord tones, distinct chords, progression) MUST cover all keys together.
- **FR-007**: A refusal MUST leave the song unchanged.

### Key Entities

- **Key stretch**: a run of melody bars in which one key holds: first bar, last bar, key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the test melody with one change, 100% of the chords belong to the key that holds at their start.
- **SC-002**: On the same melody at least 80% of the strong-beat notes are chord tones, before the change and after it, each counted alone.
- **SC-003**: For songs without a change, 0 differences in chords and notes.
- **SC-004**: The check fails when the first key is used for the whole song (planted fault).

## Assumptions

- The chords of each stretch are chosen as the chords of a short song in that key: they tend to open on that key's opening chord and to close on its final chord. A chord common to both keys as a bridge is not searched for.
- The accompaniment for a played part (MG-1535) keeps its one key; it is a different command with its own contract. This is reported as follow-up.
- Key changes take effect at bar lines, as they are stored.
