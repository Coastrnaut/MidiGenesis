# Feature Specification: Check MIDI loopback (MG-2554)

**Feature Branch**: `feat/g-transport` (group branch; no per-feature branch)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2554: rule-8 extension of the passed MG-521 (MIDI input devices). Sources RR16-0002,
RR17-0008, RR20-0002: an in-app Check MIDI loopback pairs one chosen output and one chosen input, sends N timestamped
test notes and reports received, lost, reordered, late (over 20 ms) and the 95th-percentile delay, without touching any
song. AC-1..3 @ midi-check-report; tests backlog.r8_281.ac01..ac03."

**Predecessors**: MG-521 (MIDI input, explicit device choice, loss detection) and MG-523 (MIDI output with safe reset).
Today a person who wires an output to an input (a cable or a virtual loopback port) has no way inside the app to see
whether notes arrive complete, in order and on time; they only find out while recording.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Is a late note also counted as received? → A: Yes; late is a subset of received, so lost + received = sent.
- Q: How is "reordered" counted when several notes arrive out of order? → A: A received note counts as reordered when a
  note sent after it was received before it (it arrives below the highest index already seen); each such note counts once.
- Q: Does the check run on the GUI thread with timers, or block? → A: It runs on timers without blocking the window;
  the dialog shows "checking..." and the report when it ends (about N x 10 ms + 500 ms, under 3.2 s for 256 notes).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A working loopback reports every note back (Priority: P1)

A musician chooses an output and an input in the MIDI devices dialog, presses "Check loopback" and gets a short report:
the two device names, 64 sent, 64 received, 0 lost, 0 reordered, 0 late and the 95th-percentile delay in ms, ending in
"loopback OK".

**Independent Test**: with mock ports wired so every sent message arrives at the input, run the check and read the
report.

**Acceptance Scenarios**:

1. **Given** a mock output and a mock input wired as a loopback, **When** the check sends 64 test notes, **Then** the
   report says 64 received, 0 lost, 0 reordered, 0 late, gives the 95th-percentile delay and names both devices
   (AC #1).

### User Story 2 - A broken loopback is not reported as working (Priority: P1)

When the input is not wired to the output, nothing comes back. The report says all notes were lost, names the input
that received nothing and says the loopback failed; it never says OK.

**Acceptance Scenarios**:

1. **Given** a connected output and a connected input that receives nothing, **When** the check runs, **Then** the
   report says 0 received and N lost, names the input and ends with "loopback FAILED" (AC #2).
2. **Given** a loopback that drops, reorders or delays some notes, **When** the check runs, **Then** each count is
   reported exactly, and the result is "loopback FAILED" when any note was lost or reordered and "loopback SLOW" when
   only some were late.

### User Story 3 - The check is safe (Priority: P1)

The check never changes a song, never records, and refuses to start when it cannot run cleanly.

**Acceptance Scenarios**:

1. **Given** no output (or no input) is connected, **When** the check is asked to start, **Then** it refuses with a
   message naming what is missing and sends nothing (AC #3).
2. **Given** the output is playing a song (or a recording take is active), **When** the check is asked to start, **Then** it refuses ("the output is
   playing") and the playback continues untouched.
3. **Given** a check has run, **Then** no song, track, take or recorder state has changed, and the output ended with its
   safe reset so no test note keeps sounding.

### Edge Cases

- Messages from the input that are not test notes (a keyboard played during the check, clock, other channels) are not
  counted and do not break the matching; they are reported as "other messages".
- A test note that arrives twice counts once; the extra copy is reported as a duplicate.
- The output or input is lost during the check: the check stops at once; notes not yet received count as lost, the
  report says it was stopped by the device loss and the verdict is FAILED.
- A recording take is active: the check refuses ("a recording is running; stop it first").
- A second check while one runs is refused.
- N outside 1..256 is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST pair exactly the currently chosen output and input and open no other device.
- **FR-002**: It MUST send N test notes (default 64, allowed 1..256) at a fixed spacing (default 10 ms), each note
  identifiable on its own, each followed by its note-off, and record the send time of every note-on.
- **FR-003**: It MUST match received note-ons to sent ones by identity and report: sent, received, lost (sent but not
  received within a settle time of 500 ms after the last send), reordered (received after a note sent later), late
  (received with a delay over 20 ms; late notes are also received), the 95th-percentile delay (nearest rank, whole ms; none when nothing was received), duplicates and
  other messages.
- **FR-004**: The report MUST name the output and the input and end with exactly one verdict: "loopback OK" (all
  received, none reordered, none late), "loopback SLOW" (all received in order, some late) or "loopback FAILED" (any
  lost or reordered, or stopped by device loss). Duplicates and other messages are reported but do not change the
  verdict. With nothing received it MUST say that the input received none of the
  test notes, naming the input.
- **FR-005**: The check MUST refuse to start (sending nothing) when the output or input is not connected, when the output
  is playing, when a recording take is active (the test notes would be recorded), when a check is already running, or
  when N is out of range.
- **FR-006**: The check MUST NOT change any song, track, take, recording or remembered device, and MUST end with the
  output's safe reset.
- **FR-007**: The MIDI devices dialog MUST offer "Check loopback" (enabled only when both devices are connected) and show
  the report.
- **FR-008**: The matching and report MUST be computable without any device or GUI, so they can be tested offline.

### Key Entities

- **Loopback check report**: device names, sent, received, lost, reordered, late, p95 delay, duplicates, other
  messages, stopped-by-loss flag, verdict.

## Success Criteria *(mandatory)*

- **SC-001**: With a perfect mock loopback, 100% of 64 test notes are reported received, in order, with 0 late.
- **SC-002**: With nothing wired back, the report shows 64 of 64 lost, names the input and never contains "OK".
- **SC-003**: In 100% of refused starts, zero messages are sent; after any check, the song is byte-identical.

## Assumptions

- Delays are measured on the app's own monotonic clock (send time to handling time), the same clock as MG-1434's input
  latency; the 20 ms late limit comes from the sources.
- Test notes use MIDI channel 16 so they rarely collide with a part; note n uses pitch n mod 128 and velocity
  1 + n div 128.
- Tests use mock ports only; the real WinMM path is the existing MG-521/523 port code, unchanged.
