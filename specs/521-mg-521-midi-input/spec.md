# Feature Specification: MG-521 MIDI input

**Feature Branch**: `521-mg-521-midi-input`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-521 MIDI input: Optional approved native Windows MIDI input adapter, device selection and disconnect handling. Acceptance: Mock and actual device evidence separate; no automatic recording."

**Dependency and seams**: Depends on MG-520 (piano key audition) and MG-512 (one shared transport). This feature lets a musician connect a MIDI keyboard or controller. It does not record anything; recording into a track is MG-522, and sending MIDI to an external device is MG-523. The studio opens no MIDI device unless the musician chooses one.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults under the worktree agent rules. None of them is an owner approval.

- Q: Which native Windows MIDI interface does the adapter use? → A: The classic WinMM multimedia MIDI interface (midiIn*), which is in the installed Windows SDK 10.0.26100. The Windows MIDI Services App SDK is not installed, so it was not used. On machines where Windows MIDI Services is present, WinMM is routed through that service. The choice is recorded in the research note and the evidence README.
- Q: What happens when a lost device comes back? → A: Nothing happens automatically. The musician chooses it again in the dialog (FR-004 forbids any silent switch). While a device is open, its presence is checked when the driver reports a close or error, and also every 2 seconds by name.
- Q: What is persisted? → A: Only the name of the last chosen device, in the per-user settings (`midi/inputDevice`). It preselects the device in the dialog and is never opened at startup. Nothing is stored in the song or the workspace.
- Q: Which messages are offered to the rest of the studio? → A: Channel voice messages (note on, note off, control change, program change, channel pressure, polyphonic pressure and pitch bend) with the driver timestamp. A note on with velocity 0 counts as a note off. System messages, including clock and system-exclusive, are dropped.
- Q: How are mock and actual-device evidence kept apart? → A: All behaviour tests use a mock adapter and are labelled MOCK. A separate smoke test only lists the real WinMM input devices; it opens none and asserts nothing about how many there are. That is labelled API-ENUMERATION and is not device evidence. Checking with a real device is labelled ACTUAL: owner-pending (not performed) in the evidence README.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choose a MIDI input device (Priority: P1)

The musician opens Transport > MIDI devices, sees the MIDI input devices that Windows reports by name, and chooses one. The studio opens that device and shows that it is connected. Choosing "None" closes it. Until the musician makes a choice, no device is opened.

**Why this priority**: Without choosing a device there is no MIDI input at all, and opening a device only after an explicit choice is the "approved" part of the scope.

**Independent Test**: With a mock device list of two named devices, open the dialog, choose the second device: the service reports it open by that name, and incoming messages from that device are delivered; choose None: it is closed and messages are no longer delivered.

**Acceptance Scenarios**:

1. **Given** a fresh studio, **When** it starts, **Then** no MIDI input device is open and the device list has not been opened.
2. **Given** two input devices, **When** the musician chooses "Keys B", **Then** the status reads "MIDI input: Keys B (connected)" and notes played on it are received.
3. **Given** an open device, **When** the musician chooses None, **Then** the device is closed and the status reads "MIDI input: off".

---

### User Story 2 - See incoming MIDI without recording (Priority: P1)

After choosing a device, the musician plays a few keys and sees activity, such as the last note received and a message count, so they know the connection works. Nothing is written to the song: playing on a connected keyboard never adds notes, changes the undo history or starts recording.

**Why this priority**: The acceptance names "no automatic recording".

**Independent Test**: With a mock device open and a song loaded, inject 20 note messages: the activity shows the last note and count 20; the song, the undo depth and the workspace revision are unchanged.

**Acceptance Scenarios**:

1. **Given** an open device, **When** note on 60 velocity 100 arrives, **Then** the activity reads "C4 (60) velocity 100".
2. **Given** an open device and a loaded song, **When** any number of messages arrive, **Then** the song and its undo history are unchanged.

---

### User Story 3 - Device unplugged or unavailable (Priority: P1)

If the chosen device is unplugged, is used by another program, or disappears, the studio says so in plain words ("Keys B was disconnected") and stops listening. It never switches silently to another device. When the device comes back, the musician chooses it again.

**Why this priority**: Disconnect handling is named in the scope; silent switching would surprise the musician.

**Independent Test**: With a mock device open, simulate an unplug: the service state becomes "lost" with the device name and reason, no further messages are delivered, and no other device is opened. Simulate "busy" on open: the error says the device is in use, and the state stays off.

**Acceptance Scenarios**:

1. **Given** an open device, **When** it is unplugged, **Then** the status reads "MIDI input: Keys B disconnected" and listening stops.
2. **Given** a device another program holds, **When** the musician chooses it, **Then** the message says it is in use by another program and nothing is opened.
3. **Given** a lost device, **When** another device is still present, **Then** that device is not opened automatically.

---

### User Story 4 - Keyboard and assistive access (Priority: P2)

The MIDI devices dialog can be operated entirely by keyboard. Its controls have accessible names, and its status line is announced without taking focus. The Transport menu command has a unique access key and is listed in the keyboard reference.

**Independent Test**: Every control of the dialog has a non-empty accessible name; the Transport menu entry is listed in docs/round3/ux/keyboard.md and matches the live map.

### Edge Cases

- No MIDI input devices: the list shows only "None" and says that no device was found.
- Two devices with the same name: they are listed as "Name", "Name (2)" in the order Windows reports them.
- The remembered device is absent at the next session: nothing is opened, and the dialog shows the remembered name as missing.
- A message arrives while the dialog is closed: activity is still counted, and nothing is written to the song.
- System-exclusive and real-time clock messages are ignored. Clock is not forwarded either, so a controller that sends clock cannot flood the studio.
- The device is closed when the studio closes. Closing twice is harmless.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST NOT open any MIDI input device until the musician explicitly chooses one in this session.
- **FR-002**: The musician MUST be able to list the available input devices by name, choose one, or choose none.
- **FR-003**: The status of the input MUST be visible as one of: off, connected (with the device name), disconnected (with the device name), or failed (with the reason).
- **FR-004**: Unplugging, removal or a device error MUST stop listening, report the device name and reason, and MUST NOT open any other device.
- **FR-005**: Incoming channel voice messages (note on/off, control change, program change, channel and polyphonic pressure, pitch bend) MUST be decoded with their driver timestamps and offered to the rest of the studio (for MG-522); note on with velocity 0 is a note off. System messages (system-exclusive, clock and other real-time) MUST be ignored.
- **FR-011**: While a device is open its presence MUST be re-checked by name at most every 2 seconds and on every driver close/error notice; a lost device is reopened only by a new explicit choice.
- **FR-006**: Received MIDI MUST NOT change the song, its undo history or its workspace revision, and MUST NOT start recording.
- **FR-007**: The device adapter MUST be replaceable by a mock adapter for tests. Mock evidence and actual-device evidence MUST be recorded separately, and no actual-device result may be claimed without an observed run.
- **FR-008**: The remembered device name MAY be stored in the per-user settings to preselect it in the dialog. It MUST NOT be opened automatically at startup.
- **FR-009**: The dialog MUST be keyboard operable, with accessible names, and the new menu command MUST be in the keyboard reference.
- **FR-010**: MIDI input MUST NOT make any network connection, and the composition core MUST stay free of the platform MIDI API. Incoming messages are kept in memory only (a count and the last message); they MUST NOT be logged or written to disk.

### Key Entities

- **MIDI input device**: a name reported by Windows and its current position in the device list.
- **Input state**: off, connected, lost or failed; plus the device name and the reason.
- **Incoming message**: status, channel, two data bytes and the driver timestamp in milliseconds.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 devices are opened at startup in 100% of test runs.
- **SC-002**: 100% of injected mock note messages are delivered, in order, with their timestamps, while a device is open, and 0 after it is closed or lost.
- **SC-003**: Receiving 1,000 messages leaves the song, its undo depth and its revision unchanged.
- **SC-004**: An unplug is reported within one status update and never results in another device being opened.

## Assumptions

- Native MIDI 1.0 input on Windows through the platform's classic multimedia MIDI interface. With Windows MIDI Services installed, this interface is routed through the new service. MIDI 2.0 features are out of scope.
- Monitoring through the audio renderer, so that played notes are heard, is out of scope. The shared transport renders offline, so live monitoring would need a separate low-latency path. MG-523 sends MIDI out to an external device instead.
- Only the developer's machine is available, and it may have no MIDI device. Actual-device checks are owner-pending and are recorded as not performed.
