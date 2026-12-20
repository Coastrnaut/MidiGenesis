# Feature Specification: An armed track finds its MIDI input again after a replug, with the measured input latency

**Feature Branch**: `feat/g-audio-render`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1434 (CAP-0122 part 2, MIDI input settings): after a MIDI input with the same name is unplugged and plugged back, the armed track
maps to it again and the measured input latency is shown. Test `gui.midi_input.reconnect_same_name` [fail: the armed track stays unmapped after
reconnect, or maps to another device of a different name].

## Clarifications

### Session 2026-12-20

Answered with documented, reversible defaults (autonomous run, no owner question needed).

- Q: Is the reconnect announced to assistive technology or only shown? → A: Shown in the status line through the existing recorder status
  (which MainWindow already shows on every recorder state change); no focus change.
- Q: What if the delay sample is negative (driver clock ahead of the studio clock)? → A: Negative samples are counted as 0 ms; the median is
  never below 0.
- Q: Does a reconnect clear the measured latency? → A: No; samples are kept for the same device name and cleared when another device (or none)
  is chosen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep recording after a cable wobble (Priority: P1)

A musician has armed the Piano track and plays a USB keyboard named "Keys A". The cable is pulled out and plugged back in. Without opening any
dialog, the studio connects to "Keys A" again, the Piano track is still armed and receives the keyboard's notes, and the status line says the
input is back, for which track, and the input latency measured on that keyboard.

**Why this priority**: losing the input mid-session and having to re-choose it is a common, irritating interruption; a silent mapping to a
different keyboard would be worse.

**Independent Test**: with a mock input port, arm a track, connect "Keys A", inject messages, unplug, list "Keys A" again, run the presence check
and inspect the state, the armed track, the opened device and the status text.

**Acceptance Scenarios**:

1. **Given** the Piano track is armed and "Keys A" is connected, **When** "Keys A" is unplugged, **Then** the input is reported lost and the track
   stays armed.
2. **Given** that loss, **When** a device named exactly "Keys A" is listed again, **Then** the studio opens "Keys A" (and nothing else), the input is
   connected, the Piano track is still armed, and a take started now records into Piano.
3. **Given** that loss, **When** only "Keys B" (or "Keys A (2)") is listed, **Then** nothing is opened and the input stays lost.
4. **Given** messages were received from "Keys A" before the unplug, **When** it reconnects, **Then** the status shows the measured input latency
   in milliseconds; with no message yet it says the latency is not measured yet.

---

### User Story 2 - Nothing reopens on its own when nothing is armed (Priority: P1)

A musician who has not armed any track unplugs a keyboard. When it comes back, the studio does not open it by itself; the musician chooses it
again, as today.

**Why this priority**: an input that opens itself while the musician is not recording breaks the existing promise that a device opens only on an
explicit choice.

**Independent Test**: the existing MIDI input test of an unplugged, unarmed device keeps passing unchanged.

**Acceptance Scenarios**:

1. **Given** no track is armed and "Keys B" was lost, **When** "Keys B" is listed again, **Then** it is not opened until the musician chooses it.
2. **Given** a track was armed and then disarmed, **When** the lost device returns, **Then** it is not opened.

### Edge Cases

- The device returns while busy in another program: the reopen fails, the input stays lost with the reason, and the next presence check tries again.
- The musician chooses another device or turns the input off while it is lost: no reconnect to the old name happens afterwards.
- A take was recording when the input was lost: it stopped and is pending review as today; the reconnect does not start a new take.
- Messages from before the loss that arrive late are dropped as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: While a track is record-armed and its MIDI input is lost, the studio MUST keep checking for the device at the existing presence
  interval (2 s) and MUST reopen it when a device with exactly the chosen name is listed.
- **FR-002**: The studio MUST NOT open any device of a different name (including a disambiguated duplicate such as "Keys A (2)") on its own.
- **FR-003**: After a reconnect the armed track MUST still be armed and a take MUST record from the reconnected device.
- **FR-004**: The studio MUST measure the input latency as the time between the device's timestamp of a message and the moment the studio handles
  it, report the median of the last 32 messages in whole milliseconds (negative samples count as 0), and keep the measurement for the same device name across a reconnect.
- **FR-005**: On reconnect the status MUST name the device, the armed track and the measured input latency ("input latency 4 ms, measured"), or
  "input latency not measured yet".
- **FR-006**: With no track armed (never armed, or disarmed), a lost device MUST be reopened only on an explicit choice (unchanged MG-521 rule).
- **FR-007**: Choosing another device, choosing none or turning the input off MUST cancel any pending reconnect.

### Key Entities

- **Chosen input name**: the exact (disambiguated) device name the musician chose; the only name a reconnect may open.
- **Latency measurement**: up to the last 32 delay samples of one device name; median in whole ms; empty until a message arrives.
- **Record arm**: the track that receives a take; unchanged by loss and reconnect.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the replug fixture, 1 reopen of "Keys A" and 0 opens of any other device; the armed track and the next take target the same track
  (test `gui.midi_input.reconnect_same_name`).
- **SC-002**: The latency shown after reconnect equals the median of the injected delays (fixture: known delays on a test clock).
- **SC-003**: The existing MIDI input and recording tests pass unchanged.

## Assumptions

- Tests use the mock MIDI input port and a test clock; no hardware claim is made.
- "Maps to it again" means the armed track receives input from the reopened device; the studio has one MIDI input at a time.
- The status line is the place where the measured latency is shown; no new settings page is added in this part.
