# Feature Specification: A send without any output is named (MG-4200)

**Feature Branch**: `feat/mg-4200-no-output`

**Created**: 2026-12-22

**Status**: Draft

**Input**: "When a send has written nothing at all for 5 minutes, the status and the run's output say so." Ledger row MG-4200, parent MG-3912.
Research started a stand-in about 1,000 times on an overloaded computer with build c1605ffea8. One start never wrote a line, and the lane
showed "running" until the time limit. That limit is 4 hours for real songs. The cause is not known.

## Clarifications

### Session 2026-12-22

No person was asked. Each answer is the careful and reversible default.

- Q: What can a person do about a silent send? → A: Wait, or end that one Claude Code program themselves. The run then records how the send
  ended, and only `factory rerun --cell N` sends the song again. The `STOP` file only prevents new sends; it does not end a running one (FR-007).
- Q: How often does the run print the line? → A: Once for each send, and once more when output comes. The status shows the time at every
  reading (FR-003, FR-006).
- Q: Does output on the error channel count as output? → A: No. Only the answer stream counts, because a program can complain there and
  still hang (FR-004).
- Q: Does the message change the exit code of `factory status` or `factory watch`? → A: No (FR-005).
- Q: From which moment is the time counted? → A: From the start time in the attempt's record, which is written just before the program is
  started (FR-001).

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
4. **Given** the send of scenario 1, **When** a program reads `factory status --json`, **Then** the cell has a field with the seconds since the
   start, and a cell without the message has no such field.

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
3. **Given** a send with the message whose note about the first output cannot be written, **When** the stored answer holds anything, **Then**
   the status no longer shows the message, and the note is written as soon as the notes can be written again.
4. **Given** the same song with and without the message, **When** the two requests and the arguments of the program are compared, **Then** they
   are the same, and the message holds no text of the prompt or of the song and no path of a login folder.

### Edge Cases

- The time limit is under 5 minutes: the time limit ends the send first, and no message appears.
- The runner itself is gone: the cell is `uncertain` as today; this message is only for a live runner.
- A send that ended: its outcome is shown, never this message.
- A route that does not store its output while it arrives (the API route, the mock route): nothing is said, because silence cannot be told
  from waiting there.
- Several sends at once: each cell has its own time and its own message.
- The clock is set back while a send runs: no message, and none with a negative time.
- The run's own notes (`events.log`) cannot be written or read: the status says nothing about silence, because it does not know. The run still
  prints its line.
- Only the later note, that output has come, cannot be written: the status says nothing about silence as soon as the stored answer holds
  anything, and the run tries to write the note again at every heartbeat (FR-013).
- The stall alarm of `factory watch` (10 minutes without a start or an end) stays as it is. It also comes for a song that is being written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a live send over the Claude Code route has written no output for 5 minutes since its start, `factory status` MUST show for its
  cell that no output has come and how many whole minutes have passed since the start.
- **FR-002**: `factory status --json` MUST carry the same fact as a field of the cell, with the seconds since the start.
- **FR-003**: At the same moment the run MUST print one line, once for each send, with the cell's number and the minutes, and `events.log` MUST get one entry, so
  that `factory watch` shows it.
- **FR-004**: Any output in the answer stream counts, whatever it says; text on the error channel does not. After the first output no message may appear for this send.
- **FR-005**: The message MUST NOT stop the program, change the attempt's record, change the state `sending`, send anything, count as a
  failure or change an exit code.
- **FR-006**: When output comes after the message, `factory status` MUST no longer show it, and the run MUST print one line with the time since the
  start.
- **FR-007**: The message MUST say that the request may have gone out and that nothing is sent again by itself. The command reference MUST say
  that the `STOP` file does not end a running send.
- **FR-008**: For a route that does not store its output while it arrives, nothing MUST be said.
- **FR-009**: The message MUST hold no text of the prompt or of the song, and no path of a login folder.
- **FR-010**: The request and the arguments of Claude Code MUST NOT change.
- **FR-011**: The command reference MUST describe the message and what a person can do.
- **FR-012**: The tests MUST use a stand-in program and a clock the test sets; no real program, no provider and no wait of minutes.
- **FR-013**: The status MUST NOT say that no output has come about a song that is being written. It MUST show the message only when both the run's
  notes and the stored answer say that nothing has come. A note about the first output that cannot be written MUST be tried again.

### Key Entities

- **Silent send**: a send in the state `sending` with a live runner whose program has written nothing since it started.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A person sees a silent send at most 5 minutes and one reading of the status after its start; today it can be 4 hours.
- **SC-002**: 0 messages for sends whose first output comes within 5 minutes.
- **SC-003**: 0 programs are stopped and 0 requests are sent because of the message.
- **SC-004**: After the first output, 100% of the following status readings are without the message.
- **SC-005**: A person who meets the message finds in the command reference what it means and what they can do, without reading the code.

## Assumptions

- The studio's Song factory panel is left out: it shows a cell's state from the same run folder, and the state does not change.
- 5 minutes is the ledger row's number. It is fixed; no option is added.
- The cause of the silent start is unknown and is not looked for here. The message also helps to see how often it happens.
- Claude Code writes its first line soon after its start, before any text of the model. Research's stand-in did so in all other starts; how
  long the real program takes under load was not measured.
- Whoever ends the program must find it by its own process number, because other Claude Code programs can run on the same computer. Showing
  that number is not part of this feature.
