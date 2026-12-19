# Feature Specification: MG-1495 Audition the song with its accent grid shifted

**Feature Branch**: `feat/g016-evaluation` (spec folder `1495-mg-1495-evaluation-rhythm-musician-interact`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-1495 (AC-1): "The person can audition the song with its accent grid shifted, and the MIDI stays unchanged. Test backlog.cap_0162.ac01_audition_shifted_accent_grid [fail: The shifted grid is written into the song, or nothing is heard.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: Which position does a note between two sixteenths belong to? → A: The sixteenth it starts in (its offset from the bar start divided by a sixteenth, rounded down); the note is never moved in time.
- Q: Does the audition follow the song's mute and solo settings? → A: Yes; it renders like the other offline previews, so muted parts stay silent and solo is respected.
- Q: How are fractional velocities rounded? → A: To the nearest whole number, halves away from zero, then kept within 1..127.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear the accents moved, keep the song (Priority: P1)

As a musician I want to hear my song with its accents moved by a number of sixteenth notes (for example the downbeat accent moved onto the "and"), so I can try a different feel without changing the song.

**Why this priority**: This is the acceptance. Writing the change into the song, or producing silence, are the named failures.

**Independent Test**: A planted song whose parts accent beat 1 is auditioned with a shift of 4 sixteenths: the audition is audible, its accents sit on beat 2, and the song's notes and MIDI file bytes are the same as before.

**Acceptance Scenarios**:

1. **Given** a song and a shift of N sixteenth notes, **When** the person auditions it, **Then** they get audio of the song in which each part's accent pattern is moved N sixteenths later (earlier for a negative N), and the audio is not silent.
2. **Given** the same audition, **When** it is done, **Then** the song (every note, velocity and the exported MIDI file) is exactly as it was.
3. **Given** a shift of 0 or a whole bar, **When** the person auditions it, **Then** the audition plays the song's own accents.

---

### User Story 2 - See what the audition changed (Priority: P2)

As a musician I want to know how many notes the audition played louder or softer than written, so I can tell whether the shift did anything in this song.

**Acceptance Scenarios**:

1. **Given** an audition, **When** it is produced, **Then** it reports the shift used and the number of notes whose audition velocity differs from the written one.
2. **Given** a song with flat accents (every note the same velocity at every position), **When** it is auditioned, **Then** zero notes change and the report says so.

### Edge Cases

- A song with no notes is refused (`audition.empty`): there is nothing to hear.
- A shift beyond a bar wraps around the bar (a shift of 17 in 4/4 is a shift of 1).
- A position of the bar where a part never plays gives no accent to move: notes that land on it keep their written velocity.
- Bars of another meter use their own number of sixteenths; positions are compared only within the same meter.
- Velocities stay within 1..127.
- Drum and pitched parts are handled alike, each with its own accent pattern.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The accent pattern of a part is the mean written velocity of its notes at each sixteenth position of the bar (positions counted from the bar start in sixteenths of the time map, per meter), over the whole song.
- **FR-002**: The audition copy gives each note at position s the velocity written + (pattern at position s - N, wrapped in the bar) - (pattern at s), rounded to the nearest whole number and kept within 1..127; when the part has no note at position s - N, the velocity stays as written.
- **FR-003**: The audition is rendered with the built-in offline synthesizer (no network, no external program) and returned as audio with the shift and the number of changed notes.
- **FR-004**: The song is only read: no note, velocity, track, setting or saved file of the song changes, and nothing is written to disk.
- **FR-005**: A song with no notes is refused with `audition.empty`; a render error is passed on with its own code.
- **FR-006**: The shifted copy is available on its own (without rendering), so other surfaces can play it through their own player.

### Key Entities

- **Accent pattern**: per part and meter, a mean velocity for each sixteenth position that has notes.
- **Accent audition**: shift, changed-note count, the shifted copy, the audio.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song the audition's peak level is above -40 dBFS (it is heard), and its audio differs from the unshifted render.
- **SC-002**: After the audition the song's notes and its exported MIDI file are byte-identical to before (100%).
- **SC-003**: The test `backlog.cap_0162.ac01_audition_shifted_accent_grid` passes.
- **SC-004**: No existing test, golden or metric value changes.

## Assumptions

- "Accent grid" is the per-position velocity pattern of each part; shifting it moves where the loud and soft notes fall without moving any note in time.
- The built-in oscillator synthesizer is the audition sound, as for the other offline previews; DAW or SoundFont auditions are out of scope.
- Delivery is a Qt-free core function with its test; the studio's play button and CLI options are not part of this feature.
