# Feature Specification: MG-523 External MIDI output

**Feature Branch**: `523-mg-523-external-midi-output`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-523 External MIDI output: Optional native device output with all-notes-off and safe reset. Acceptance: Mock timing and actual device validation separate."

**Dependency and seams**: This feature depends on MG-522 and MG-521, which provide the MIDI devices dialog, the device choice and the loss-handling pattern. It also depends on MG-512, the single song transport. The feature lets the musician send the song to an external MIDI instrument or a software synthesizer port. It is optional, and no output device is opened unless the musician chooses one. It never changes the song.

## Clarifications

### Session 2026-11-30

These were resolved on my own as documented, reversible defaults under the worktree agent rules. None of them is an owner approval.

- Q: Where does the output choice live? → A: In the same MIDI devices dialog as the input (MG-521). There is an output combo with None and the devices, and a status line. The remembered name is saved under `midi/outputDevice` in the per-user settings and is never opened automatically.
- Q: Which clock schedules messages? → A: A monotonic clock read on the GUI thread by a precise 2 ms timer. Tests replace it with a mock clock and pump messages on demand. That is MOCK timing evidence, and real-device timing is not measured.
- Q: Does the in-app Stop also stop external playback? → A: Yes. Transport > Stop (.) stops both, and the external output sends the safe reset. Space (Play/Pause) plays the in-app preview, which stops external playback first (FR-007).
- Q: Which messages are sent? → A: Program change at time 0 for each audible track, then the track's control events (CC, pitch bend, pressure) and notes on its channel. Mute and solo are respected. No MIDI clock, song position or system-exclusive messages are sent.
- Q: What does the native device reset add? → A: After the explicit 64-message reset, the device's own reset turns off every note on every channel and releases sustain, as S604 describes. This is a backstop on real hardware; the mock counts it as one reset.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose an output device (Priority: P1)

The musician opens Transport > MIDI devices, chooses a MIDI output device by name, and sees that it is connected. Choosing None closes it. Nothing is opened until a device is chosen.

**Why this priority**: Without a chosen device there is no external output, and the "optional" requirement depends on that choice being explicit.

**Independent Test**: With a mock output listing two devices, choosing one opens it, and choosing None closes it. At startup no output device is opened and the device list is not read.

---

### User Story 2 - Play the song on the external device (Priority: P1)

The musician chooses Transport > Play on external MIDI device. Every unmuted track is sent to the device with its program and channel, and each note goes out at its time on the song's tempo map. The in-app preview stops first so the two never sound together. Stop ends the playback.

**Why this priority**: This is the feature itself.

**Independent Test**: With the mock output and a mock clock, start playing a song with notes at 0, 0.5 and 1.0 s. After advancing the clock to 0.49 s, only the program changes and the first note-on have been sent. At 0.5 s the first note-off and the second note-on have been sent, in that order. Every message is sent no earlier than its due time, and no more than one timer interval after it as measured on the mock clock. A muted track sends nothing.

**Acceptance Scenarios**:

1. **Given** a connected output and a song, **When** Play external is chosen, **Then** each track's program change is sent first and notes follow at their times.
2. **Given** a muted track, **Then** none of its messages are sent.
3. **Given** two notes of the same pitch back to back, **Then** the note-off is sent before the next note-on.

---

### User Story 3 - All notes off and safe reset (Priority: P1)

Whenever external playback stops, nothing keeps sounding on the device. This covers Stop, Panic, the end of the song, choosing another device or None, closing the studio, and starting playback again. A safe reset goes out every time:

- note-offs for every note still sounding;
- sustain off, All Sound Off, Reset All Controllers and All Notes Off on all 16 channels;
- the device's own reset.

Transport > MIDI panic sends the same reset at any time.

**Why this priority**: The scope names all-notes-off and safe reset; stuck notes on hardware are the main risk.

**Independent Test**: Start playback and stop after the first note-on. The mock receives a note-off for that note, then 64 controller messages (4 on each of 16 channels), then one device reset. Panic while idle sends the 64 controller messages and the device reset.

---

### User Story 4 - Device lost during playback (Priority: P2)

If the device disappears or stops accepting messages during playback, playback stops, the status says the device was disconnected, and nothing else is opened.

**Independent Test**: The mock rejects the next message as a lost device. Playback stops, the state becomes "disconnected", and no further messages are attempted.

### Edge Cases

- **No output chosen**: Play external is refused with "Choose a MIDI output first (Transport > MIDI devices)".
- **A song with no unmuted notes**: playback is refused with "Nothing to play".
- **The device is busy or missing when it is chosen**: a clear reason is shown, and nothing else is opened.
- **Play external while already playing**: the earlier playback stops with a safe reset first.
- **Song edits during external playback**: playback continues with the material it started with. Pressing Play external again sends the current song.
- **Studio close**: a safe reset is sent and then the device is closed.
- **The in-app transport starts playing** (Space) while external playback is running: external playback stops with a safe reset, so the two never sound together.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: No output device MUST be opened until the musician chooses one; the choice MAY be remembered per user only to preselect it.
- **FR-002**: Play external MUST send every audible track's program change at the start, then its control events and notes at their times on the song's tempo map, with mute and solo respected. At equal times, note-offs MUST come before note-ons.
- **FR-003**: Messages MUST be sent no earlier than their due time and with bounded lateness (one timer interval when the clock is exact).
- **FR-004**: Every end of playback MUST send the safe reset: note-offs for every sounding note, then sustain off, All Sound Off, Reset All Controllers and All Notes Off on each of the 16 channels, then the device's reset. This covers Stop, Panic, the end of the song, a device change, close, and a restart.
- **FR-005**: A MIDI panic command MUST send the safe reset at any time.
- **FR-006**: A send failure that means the device is lost MUST stop playback, report the loss, and open nothing else.
- **FR-007**: External playback and the in-app preview MUST NOT sound together. Starting either one stops the other.
- **FR-008**: External output MUST NOT change the song or its history. It uses no network; only the per-user device preselection `midi/outputDevice` is stored.
- **FR-009**: Mock timing evidence MUST be kept separate from actual-device validation, which is owner-pending and never claimed.
- **FR-010**: The new commands MUST be keyboard reachable and listed in the keyboard reference. The dialog's output controls MUST be named for assistive technology.

### Key Entities

- **Output device**: name, state (off, connected, lost or failed) and the reason for that state.
- **Scheduled message**: time in seconds and a packed MIDI 1.0 short message.
- **Sounding notes**: the (channel, pitch) pairs struck and not yet released.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the mock clock, 100% of scheduled messages are sent in order, none early, and each within one 2 ms timer interval of its due time.
- **SC-002**: After any of the 6 stop paths, the mock received a note-off for every note it was sent a note-on for, plus 64 reset controller messages.
- **SC-003**: Playing externally changes 0 bytes of the song and adds 0 history steps.
- **SC-004**: A lost device stops playback after the first failed send, with 0 further send attempts.

## Assumptions

- Output uses the platform's classic MIDI 1.0 interface, the same choice as MG-521 for input. Message scheduling happens in the application.
- Timing on a real device depends on the driver, and the system's timer resolution limits it. Real-device timing and the absence of audible stuck notes are owner-pending checks; they are not claimed.
- The song is sent as written, with mute and solo applied. The preview-only mixer trims (MG-516) apply only to the in-app renderer.
- MIDI clock, song-position messages and system-exclusive messages are out of scope.
