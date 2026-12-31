# Feature Specification: In the layered roll a key sounds with the active track's instrument

**Feature Branch**: `feat/mg-4479-4635-lock-ref-write-order`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4489. In the layered roll a key sounds with the active track's instrument. Fault: the key sound asks the single-track roll which track is active; the shell's keyboard, the layered roll's drag sound and the velocity lane share that question; Alt+Up/Down and a click on a timeline lane change only the layered roll's track. Swapping the one shared question would break the single-track roll's own key strip. Source: research JPEND RRR.md, MG-4489."

## Background

The main window has two piano rolls: the single-track roll with its own key strip, and the layered roll of the studio shell
with its own keyboard, a sound while a note is dragged, and a velocity lane. All of these play a key through one key sound,
and that key sound asks only the single-track roll which track is active (src/gui/mainwindow.cpp:752-754 at 4fd72c77b9;
studio_shell.cpp:562-573 shares it). Alt+Up/Down in the layered roll and a click on a timeline lane change only the layered
roll's track. So after either, a key in the layered roll sounds with the instrument of another track.

Worked example (research): track 1 piano (program 0, channel 0), track 2 strings (program 48, channel 1), track 3 drums (channel 9).
Program and channel numbers in this spec are counted from 0, as the sound's key names them.
Track 2 is made active in the layered roll and D2 is pressed: the person must hear strings; today they hear the piano. With
track 3 active, D2 must be the snare. A build that makes the one shared question ask the layered roll instead breaks the
other keyboard: a key beside the single-track roll that shows the piano then sounds as strings.

## Clarifications

### Session 2026-12-25

- Q: Does the transport status line, which names the active track, change in this id? → A: No. Only the key sounds change here; the other commands and texts that read the single-track roll's track are MG-4986's.
- Q: Is the drag sound in scope when the person has switched it off? → A: Only when it is switched on (MG-1560's setting); with it off nothing sounds, as today.
- Q: How does the test read what was heard? → A: From the key sound the transport holds (its program, channel and pitch, as the sound's key names them); no audio is compared and nobody listens.
- Q: Which roll counts for the shell's keyboard when both rolls show the same track? → A: Always the layered roll for the shell's keyboard, drag and velocity lane, and always the single-track roll for its own strip; equal tracks give equal sounds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The layered roll's keys sound with its active track (Priority: P1)

A person moves to another track in the layered roll and plays a key, drags a note or sets a velocity. The sound is the
instrument and channel of the track that is active in the layered roll at that moment.

**Why this priority**: a key that sounds with another instrument misleads the person while they choose notes; it is the
fault the id names.

**Independent Test**: in the main window with the shell's own layered roll and keyboard, a song of at least two tracks
(track 1 program 0 channel 0, track 2 program 48 channel 1); track 2 is made active in the layered roll only, never through
the single-track roll; a key is pressed; the sound that the transport holds names program 48 and channel 1 (both counted
from 0).

**Acceptance Scenarios**:

1. **Given** the song above with track 1 active in the single-track roll and track 2 active in the layered roll,
   **When** the person presses a key on the layered roll's keyboard, **Then** the sound uses program 48 and channel 1
   (track 2). [planted: the single-track roll's track is asked]
2. **Given** the same, **When** the person drags a note in the layered roll with its sound switched on, or sets a
   velocity in the velocity lane, **Then** the sound uses track 2's program and channel.
3. **Given** track 3 on the drum channel (9) is active in the layered roll, **When** a key is pressed,
   **Then** the sound is the drum of that key number on the drum channel.

---

### User Story 2 - The single-track roll's strip keeps its own track (Priority: P1)

A person who works in the single-track roll plays its key strip while the layered roll has another track active. The
sound stays the single-track roll's own track.

**Why this priority**: the naive fix moves the fault to this keyboard; both must be right together.

**Independent Test**: the same song; track 1 in the single-track roll, track 2 in the layered roll; a key on the
single-track strip gives program 0 and channel 0 (track 1).

**Acceptance Scenarios**:

1. **Given** track 1 active in the single-track roll and track 2 in the layered roll, **When** a key on the single-track
   roll's strip is pressed, **Then** the sound uses track 1's program and channel. [planted: one common track for both keyboards]

---

### User Story 3 - The edges of a key sound (Priority: P2)

**Why this priority**: they decide what the person hears in less common states.

**Independent Test**: the same rig with no active track, and with a held key whose track changes.

**Acceptance Scenarios**:

1. **Given** no track is active in the layered roll, **When** a key on its keyboard is pressed, **Then** it sounds as piano
   (program 0, channel 0) and never with the single-track roll's track.
2. **Given** a key sounding for track 1, **When** the same pitch with the same velocity is pressed for track 2, **Then** a
   new sound starts with track 2's instrument (today it is kept as it is).
3. **Given** a song, **When** a key sounds in any of the ways above, **Then** no note changes and no undo step is added.

### Edge Cases

- The layered roll's active track is read at the moment of each press, not when the keyboard was made.
- With the drag sound switched off (MG-1560) nothing sounds while dragging, as today.
- The transport status line and the other commands that read the single-track roll's track are left to MG-4986.
- A locked or muted active track still sounds its instrument: a key sound is not an edit and not the song's playback.
- A track removed while it is active: the roll makes its first track active that is shown and can be edited there, and the key sounds with
  that track, never with the removed one. When there is none, no track is active and the key sounds as piano. (Corrected 2026-12-28; before,
  this line named the piano for every case.)
- The second editor window (aux window) has its own roll; it keeps its own keyboard and track and is not changed here.
- MG-4519 (timeline and inspector follow the active track) changes the same place in studio_shell.cpp; MG-4489 is built
  first and its test passes with MG-4519's change taken out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A key on the layered roll's keyboard, a note sound while dragging in the layered roll and a velocity sound
  from its velocity lane MUST use the instrument (program) and channel of the layered roll's active track at the moment of
  the press.
- **FR-002**: A key on the single-track roll's strip MUST use the single-track roll's own active track, whatever track the
  layered roll has.
- **FR-003**: With no active track in the roll that is asked, the key MUST sound as piano (program 0, channel 0)
  and MUST NOT use the other roll's track.
- **FR-004**: A track on the drum channel MUST give the drum sound of the key's number.
- **FR-005**: A press of the same pitch and velocity for another track than the one sounding MUST start a new sound with
  that track's instrument.
- **FR-006**: A key sound MUST change no note, version or undo history.
- **FR-007**: The test MUST use the shell's own layered roll and keyboard inside the main window with at least two tracks
  and MUST make the track active only through the layered roll (never by setting the single-track roll's track).
- **FR-008**: Each planted fault (the single-track roll's track asked; one common track for both keyboards) MUST turn its
  test red with its own failure and green again after revert.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

### Key Entities

- **Active track of a roll**: the track a roll edits; each roll has its own.
- **Key sound**: the short sound of one pitch with a track's program and channel; held at most a fixed time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested presses through the layered roll's keyboard, drag and velocity lane, the sound's program
  and channel equal those of the layered roll's active track.
- **SC-002**: In 100% of the tested presses on the single-track strip, the sound's program and channel equal those of the
  single-track roll's track while the layered roll has another track.
- **SC-003**: Both planted faults are red with their own failure and green after revert.
  Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.
- **SC-004**: The test stays green with MG-4519's change taken out.

## Assumptions

- The stored sound's program and channel (the transport's loaded key sound) are the measure; nobody listens.
- The aux window and the generator auditions keep their own paths.
- No new text is shown to the person.
