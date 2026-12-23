# Feature Specification: A send without any output is named (MG-4200)

**Feature Branch**: not set; the code comes after the publication of `feat/mg-4182-one-reading`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "When a send has written nothing at all for 5 minutes, the status and the run's output say so." Ledger row MG-4200, parent MG-3912.
Research started a stand-in about 1,000 times on an overloaded computer with build c1605ffea8. One start never wrote a line, and the lane
showed "running" until the time limit. That limit is 4 hours for real songs. The cause is not known.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A silent send is seen after five minutes (Priority: P1)

A person runs songs over Claude Code for hours. One start hangs before it writes anything. Today everything looks as if the song is being
written, and the lane is lost until the time limit. The person wants to see it early and then decide.

**Why this priority**: it is the whole purpose; up to 4 hours of a lane are lost without it.

**Independent Test**: a stand-in program that starts and writes nothing, with a clock the test controls.

**Acceptance Scenarios**:

1. **Given** a send that has written nothing since its start, **When** 5 minutes have passed, **Then** `factory status` names the cell and says
   that nothing has come for that many minutes since the start.
2. **Given** the same send, **When** 5 minutes have passed, **Then** the run prints one line that says the same.
3. **Given** the same send at 4 minutes and 59 seconds, **When** the status is read, **Then** it says nothing about it.

---

### User Story 2 - A slow start gives no false alarm (Priority: P1)

Claude Code can take a while before its first line. A message about such a send would teach people to ignore it.

**Why this priority**: a message that is often wrong is worse than none.

**Independent Test**: a stand-in that writes its first line after 4 minutes on the test's clock and then nothing for a long time.

**Acceptance Scenarios**:

1. **Given** a send that writes its first line after 4 minutes, **When** any later time comes, **Then** neither the status nor the run says
   that nothing came.

---

### User Story 3 - The person decides, the program only tells (Priority: P1)

Nobody knows whether the request of a silent send went out. Stopping and sending it again could pay for the same song twice.

**Why this priority**: the project's rule is that an uncertain request is never sent again by itself.

**Independent Test**: count the starts of the stand-in while the message stands.

**Acceptance Scenarios**:

1. **Given** a send with the message, **When** more time passes, **Then** the program is not stopped before its time limit, nothing is sent
   again and the cell stays `sending`.
2. **Given** a send with the message, **When** its first output comes, **Then** the status no longer shows the message, and the run prints
   one line that output has come, with the time since the start.

### Edge Cases

- The time limit is under 5 minutes: the time limit ends the send first, and no message appears.
- The runner itself is gone: the cell is `uncertain` as today; this message is only for a live runner.
- A send that ended: its outcome is shown, never this message.
- A route that does not store its output while it arrives (the API route, the mock route): nothing is said, because silence cannot be told
  from waiting there.
- Several sends at once: each cell has its own time and its own message.
- The clock is set back while a send runs: no message, and none with a negative time.
- The output file cannot be read by the status: the status says nothing about silence, because it does not know.
- The stall alarm of `factory watch` (10 minutes without a start or an end) stays as it is. It also comes for a song that is being written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a live send over the Claude Code route has written no output for 5 minutes since its start, `factory status` MUST show for its
  cell that no output has come and how many whole minutes have passed since the start.
- **FR-002**: `factory status --json` MUST carry the same fact as a field of the cell, with the seconds since the start.
- **FR-003**: At the same moment the run MUST print one line with the cell's number and the minutes, and `events.log` MUST get one entry, so
  that `factory watch` shows it.
- **FR-004**: Any output of the program counts, whatever it says. After the first output no message may appear for this send.
- **FR-005**: The message MUST NOT stop the program, change the attempt's record, change the state `sending`, send anything or count as a failure.
- **FR-006**: When output comes after the message, `factory status` MUST no longer show it, and the run MUST print one line with the time since the
  start.
- **FR-007**: The message MUST say that the request may have gone out and that nothing is sent again by itself.
- **FR-008**: For a route that does not store its output while it arrives, nothing MUST be said.
- **FR-009**: The message MUST hold no text of the prompt or of the song, and no path of a login folder.
- **FR-010**: The request and the arguments of Claude Code MUST NOT change.
- **FR-011**: The command reference MUST describe the message and what a person can do.
- **FR-012**: The tests MUST use a stand-in program and a clock the test sets; no real program, no provider and no wait of minutes.

### Key Entities

- **Silent send**: a send in the state `sending` with a live runner whose program has written nothing since it started.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A person sees a silent send at most 5 minutes and one reading of the status after its start; today it can be 4 hours.
- **SC-002**: 0 messages for sends whose first output comes within 5 minutes.
- **SC-003**: 0 programs are stopped and 0 requests are sent because of the message.
- **SC-004**: After the first output, 100% of the following status readings are without the message.

## Assumptions

- 5 minutes is the ledger row's number. It is fixed; no option is added.
- The cause of the silent start is unknown and is not looked for here. The message also helps to see how often it happens.
- Claude Code writes its first line soon after its start, before any text of the model. Research's stand-in did so in all other starts; how
  long the real program takes under load was not measured.
- What a person can do: look at the computer, wait, or end the run with the `STOP` file and later use `factory rerun --cell N`.
