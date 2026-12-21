# Feature Specification: Bench reports round-trip loopback latency, jitter and the device path

**Feature Branch**: `feat/g-perf-bench`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3804, AC-1: "The bench reports round-trip loopback latency, jitter and the device path used, and says not
measured when there is no loopback device; tests use a stand-in and the report never presents stand-in numbers as a
measurement. Test backlog.cap_0315.ac04_loopback_latency_jitter [fail: only a mean latency is reported, or a number appears
without a device.]"

## Background

The MIDI devices dialog has a pass-or-fail loopback check in whole milliseconds (MG-2554). It says whether a cable works; it
does not say how long the round trip takes in detail or how much that changes from note to note.

- **Loopback device**: a cable or a driver that sends a MIDI output back into a MIDI input.
- **Round trip**: from sending a test note until the program handles the same note on its way back.
- **Jitter**: how much the round trip changes from note to note.
- **Stand-in**: known delays in place of a device, used to prove the arithmetic.

## Clarifications

### Session 2026-12-21

- Q: MIDI or sound round trip? → A: MIDI; the program can send and receive it. It records no sound, so the report says that
  sound devices are not measured (FR-008, Assumptions).
- Q: Does the bench look for a loopback on its own? → A: No; it opens only the two names the operator gives, because test
  notes sent to an unknown output could sound on an instrument (FR-006).
- Q: Does this change the pass-or-fail check of the dialog? → A: No; that check, its words and its limits stay (Background).
- Q: When is a note lost? → A: When it is not back after 500 ms. It is counted as lost and never sent again (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The operator measures the round trip of a device path (Priority: P1)

The operator connects a loopback, names the output and the input, and gets latency, jitter and the path used. Without a
loopback the report says that nothing was measured, and why.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: run without a device, with a device that does not exist, and with a stand-in of known delays.

**Acceptance Scenarios**:

1. **Given** no device is named, **When** the bench runs, **Then** the report says not measured, gives the reason and holds no
   latency.
2. **Given** a named device that is not there, **When** the bench runs, **Then** the report says not measured, names the path
   that was tried and the reason, and holds no latency.
3. **Given** a stand-in with known delays, **When** the bench runs, **Then** its figures are exactly those of the delays, they
   stand in a block of their own, and the report still says not measured.
4. **Given** a loopback device, **When** the bench runs, **Then** the report gives the latency (p50, p95, max), the jitter
   (standard deviation, p95 minus p50, most minus least), the notes sent, back and lost, and the device path.
5. **Given** a report with only a mean, or with a number and no device, **When** the test reads it, **Then** the test fails.

### Edge Cases

- No note comes back: not measured; the reason says that there is no loopback between the two.
- Some notes are lost: the figures are over the notes that came back, and the lost ones are counted beside them.
- A device is lost during the run: not measured, with the number of notes sent until then.
- The report file exists: refused; no device is opened.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bench MUST send one test note at a time and measure from the send until the program handles it.
- **FR-002**: Latency MUST be reported as p50, p95 and max, and jitter apart from it as standard deviation, p95 minus p50 and
  most minus least, with a resolution finer than one millisecond.
- **FR-003**: The report MUST name the device path: output, input and the system interface of each.
- **FR-004**: Without a measurement the report MUST say so with the reason and MUST hold no round-trip number.
- **FR-005**: Stand-in figures MUST stand in a block named as a stand-in, and the report MUST still say not measured.
- **FR-006**: The bench MUST open a device only when the operator names both ends, and MUST leave no note sounding.
- **FR-007**: Lost notes MUST be counted and shown. No note is sent twice and no run is chosen.
- **FR-008**: The report MUST say that sound devices are not measured.
- **FR-009**: The test MUST open no device and MUST NOT judge a speed.

### Key Entities

- **Report**: measured or not, reason, device path, round trip (latency, jitter, notes) or stand-in block.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For known delays all 6 figures and all 3 counts are exact.
- **SC-002**: 0 of the runs without a loopback device hold a round-trip number.
- **SC-003**: 6 of 6 planted reports fail the test, among them "only a mean" and "a number without a device".

## Assumptions

- The device path is a MIDI path. The program records no sound, so a cable from a sound output to a sound input has no
  reader; the report says so.
- A real measurement needs the operator's cable or loopback driver. None is installed or claimed by this feature.
- The round trip holds the program's own event queue, because that is what a player waits for.
