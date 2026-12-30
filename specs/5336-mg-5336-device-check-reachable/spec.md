# Feature Specification: The sound device check can be started by a person

**Feature Branch**: `feat/g17-small-faults` (ledger id MG-5336, spec folder `specs/5336-mg-5336-device-check-reachable`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5336; audit of MG-099 (`audit-700/other-faults.md`, `closeout/reads-audit-other.md` section 4).

## Background (facts at 99bcdd641e)

FR-003 of MG-099 asks for a report of its own about the sound device. The check exists: it plays a short sound on the default output and
notes whether the device took it. Only a developer's measuring tool starts it. A person who hears nothing can't start it and sees no report.
Pressing Play without a device does say "no audio output device".

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Where does the window offer the check? → A: In the Instrument preview panel, the panel for the sound source, as a button "Check sound
  device" with its report below it. It is reached with View > Instrument preview and in the Arrange workspace's Sound panel.
- Q: Does the report say that the person can hear the sound? → A: No. The program only knows that the device took the sound. The report says so
  and names what to look at when nothing was heard.
- Q: What if something is playing? → A: The check isn't done; the report says to stop it first. The playing sound isn't touched.
- Q: What does a window do that was opened without a sound device on purpose (tests)? → A: It opens no device and says that the check wasn't done.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person checks the sound device and reads the result (Priority: P1)

**Why this priority**: it is the missing requirement; without it a person can't tell a silent song from a missing device.

**Independent Test**: press the button in a window whose computer has no sound device (planted) and read the report.

**Acceptance Scenarios**:

1. **Given** no sound device, **When** the person presses Check sound device, **Then** the report says that none was found and what to do.
2. **Given** a device that takes the sound, **When** the check is done, **Then** the report names the device, says that it took the sound, and
   says what to look at if nothing was heard.
3. **Given** a device that takes no sound, **When** the check is done, **Then** the report names the device and the reason, if one is known.
4. **Given** something is playing, **When** the person presses the button, **Then** it goes on playing and the report says to stop it first.

### User Story 2 - Play without a device still says so (Priority: P1)

**Why this priority**: it is what a person notices first, and it must not get worse.

**Independent Test**: press Play in a window whose computer has no sound device (planted).

**Acceptance Scenarios**:

1. **Given** no sound device and a song with notes, **When** the person presses Play, **Then** the status line says "no audio output device" and
   nothing plays.
2. **Given** the same, **When** the person presses Preview instrument, **Then** the panel says that playback is unavailable, with that reason.

### Edge Cases

- The button is pressed twice: it can't be pressed while the check runs.
- The window is closed while the check runs: the check ends without a report.
- The sound driver blocks when the device is started or stopped: the window waits for it, as it does with Play today, and the report comes when
  the driver answers. The program sets no limit for that; SC-001 speaks of a driver that answers.
- The check never starts by itself, also not when the window or the panel opens.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The window MUST offer the check of the sound device as a button that can be used with the keyboard and has a spoken name.
- **FR-002**: After the check a report MUST be shown and announced that tells one of: no device found; the device took the sound; the device was
  found but took no sound. It MUST name the device when there is one.
- **FR-003**: The report MUST NOT claim that the sound was heard.
- **FR-004**: While something plays the check MUST NOT start, and the report MUST say why.
- **FR-005**: The check MUST run only when the person starts it, and MUST NOT change the song or the undo list.
- **FR-006**: Play and Preview instrument without a device MUST still give the reason "no audio output device".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A person gets the report with 1 press and in under 2 seconds, when the sound driver answers.
- **SC-002**: 3 of 3 results of the check have their own words, and 2 of 2 reasons for not checking.
- **SC-003**: 0 changes in the song and the undo list; 0 checks without a press.

## Assumptions

- The check plays the program's own short sound on the default output; it sends, stores and asks for nothing.
- Whether a real device sounds right is for the person to judge; the tests use a planted missing device and planted results.
- Choosing another output device isn't part of this feature.
