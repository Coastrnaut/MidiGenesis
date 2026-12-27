# Feature Specification: Two programs never lose a line in a shared log

**Feature Branch**: `feat/mg-4774-4777-shared-logs`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4774: two programs that add a line to the same shared log at once both keep their line, whole. A durable append always lands at the current end of the file; one shared step locks the log, starts on a fresh line when the last line was cut off, runs an optional check and appends, all under one lock. Send confirmations, refusal, outcome and call lines and the revision journal use it. Bytes of a normal line, durability, error codes and injected faults stay the same; a person's existing record is never repaired." Source: findings H4 and H6 of the research sweep of 2026-12-25; the lead confirmed H4 in the code.

## Clarifications

### Session 2026-12-25

Autonomous run: reversible defaults recorded by the build agent, not owner approvals.

- Q: Does a writer wait for another program or refuse at once? → A: It waits up to 10 seconds, the limit the AI call log already has, or 2 seconds in the window's own thread, then refuses with nothing written (FR-004).
- Q: What happens to a failed confirmation line? → A: As today: the send does not start and the person is told that nothing was sent. A failed outcome or refusal line stays without a message, as today; an outcome waits at most 2 seconds, because the window waits with it.
- Q: Is a half line cut off after a failed write? → A: No. It stays as evidence and the next line starts on a fresh line (FR-010). Only chained records cut (MG-4757).
- Q: Does a last line that lacks only its line end count? → A: Yes. When it reads as a whole line, every check counts it, because the next line ends it and makes it readable (FR-003). The outside reader found this gap (B1).
- Q: What happens when the record of a Claude Code send that has run can't be written? → A: The answer stays and the person is told at once that the record is missing (FR-013). MG-4610 later names such a call at the next opening.
- Q: Do the two usage logs of the Claude Code login use the shared step? → A: The log of usage starts, no: it is written while the login's usage lock is held, and waiting there for a second lock could make other programs write the usage state without the lock (B2). The usage log, yes: its readings are written without that lock. Its one line that can be written with that lock held (a failed write of the shared state) never waits; when the log is in use at that moment, it is added as before.
- Q: Which small parts of H6 and H7 belong here? → A: The revision journal and the corrections, because they only call the shared step. The rest is listed under Assumptions.

## User Scenarios & Testing *(mandatory)*

The studio keeps small logs with one line per event: a person's "yes, I may send this imported song", a refused send, the outcome of an AI action, a change of a selected version.
Two studio windows, or a window and a command, can write to the same log. On Windows a program looks up the end of the file and then writes there. When two programs look at the
same moment, the second one writes over the first one's line, and both are told that it worked. And when a program was cut off in the middle of a line, the next line is glued to
the half line, so neither can be read.

### User Story 1 - Two programs write at the same time (Priority: P1)

A person has two studio windows open and confirms an imported song in each at the same moment. Both confirmations are in the log.

**Why this priority**: a lost line may be the only proof of a person's consent.

**Independent Test**: let several programs add many lines to one log at the same time without any lock of their own, and count the lines.

**Acceptance Scenarios**:

1. **Given** an empty log, **When** 8 programs add 200 lines each at the same time without a lock of their own, **Then** the log holds 1600 whole lines, each exactly once.
2. **Given** two programs that send requests for one song through the Claude API at the same time, **When** all have ended, **Then** every open and closing line of that song's record of paid requests (`calls.jsonl`) is there and whole.
3. **Given** two programs that confirm an imported song at the same time, **When** both report success, **Then** both confirmations can be read from the log.

---

### User Story 2 - The line after a cut-off line stays readable (Priority: P1)

The computer stopped while a line was being written. The next line starts on a line of its own.

**Why this priority**: today the new line is lost together with the half one, and the person is told that it was saved.

**Independent Test**: put half a line at the end of a log, add a line, and read the log.

**Acceptance Scenarios**:

1. **Given** a log of send confirmations that ends in half a line, **When** the person confirms a song, **Then** the new confirmation is a whole line and the half line is unchanged.
2. **Given** a journal of selected versions that ends in half a line, **When** a new selection stops right after the switch and the program recovers, **Then** recovery decides from the new selection's entry, not from an older one.

---

### User Story 3 - A check and its line belong together (Priority: P2)

A line that is only allowed when the log doesn't hold something yet (one correction per title) is checked and written in one step, so two programs can't both pass the check.

**Why this priority**: it is the base that the spending and call logs need. The correction record is its first user; no window or command of the product records corrections yet, only the store's tests do.

**Independent Test**: let two programs record a different correction for one title at the same time.

**Acceptance Scenarios**:

1. **Given** no correction for a title, **When** two programs record different corrections at the same time, **Then** exactly one is in the log and the other program is told that the title already has one.

### Edge Cases

- The log does not exist yet: it is made with the first line, as today.
- Another program holds the log for longer than the wait limit: the line is refused, nothing is written.
- A program ends or crashes while it holds the log: the next one goes on.
- The end of the log can't be read: the line is refused, not glued.
- The disk is full or a write stops halfway: the error is reported as today; the half line stays, and the next line starts on a fresh line.
- An older version of the program adds a line without the lock: it can still glue its own line to a half line, but no whole line of this version is written over.
- The last line is whole but has no line end: it counts in every check, and the next line is written on a line of its own.
- The lock can't be made at all: the line is refused with a sentence of its own.
- The same person is signed in twice on one Windows computer, or on Linux or macOS two programs use different temporary folders: the lines stay whole, but these programs don't share the lock. A check, such as a limit, doesn't hold between them. The studio is made for one sign-in at a time.
- The log is on a network drive: the lock still keeps this computer's programs apart; two computers are not kept apart.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every durable append MUST place its bytes at the end that the file has at the moment of writing, so that two programs on one computer that append without a lock never write over each other. This covers the record of paid Claude API requests (`calls.jsonl` of each song), which adds its lines this way.
- **FR-002**: The durability of an append, its error codes (`io.open`, `io.write`, `io.flush`, `io.disk_full`) and the test faults MUST stay as they are.
- **FR-003**: There MUST be one shared step that takes the log's lock, starts on a fresh line when the last line has no line end, runs the caller's check, and appends the line, all before the lock is given back.
  When the last line has no line end but reads as a whole line, a check MUST count it like any other line. A line that was cut off MUST never count as if it weren't there in a log about money: MG-4775 and MG-4776 say how they count it.
- **FR-004**: The shared step MUST wait at most 10 seconds for the lock, and at most 2 seconds when the window itself waits with it: send confirmations and outcomes (ruling 368). After that it MUST refuse with `io.lock_timeout` and write nothing. A program that ended MUST NOT keep others waiting.
- **FR-005**: When the caller's check refuses, the shared step MUST write nothing and return the check's own error.
- **FR-006**: When the end of an existing log can't be read, the shared step MUST refuse with `io.read` and write nothing.
- **FR-007**: These writers MUST use the shared step: the send confirmations (both kinds), the outcome lines of the Claude API and Claude Code routes, the Claude Code call and refusal lines, the journal of selected versions and the corrections.
  The usage log of the Claude Code login MUST use it too, with a wait of at most 2 seconds; a reading that can't be recorded pauses the sends, as today. A line that is written while the login's usage lock is held MUST NOT wait for the log. The log of usage starts MUST stay as it is.
- **FR-008**: The AI call log (`provider-calls.jsonl`), which already works this way, MUST use the same shared step instead of its own copy, with its lock name, numbering and messages unchanged.
- **FR-009**: The bytes of a normal line MUST be the same as before this feature.
- **FR-010**: A half line that is already in a log MUST NOT be changed, removed or repaired.
- **FR-011**: The one-correction-per-title check MUST be made under the lock that also covers the line.
- **FR-012**: When a confirmation line can't be written, the send MUST NOT start and the person is told so, as today.
- **FR-013**: When the record of a Claude Code send that has run can't be written, the answer MUST be kept, nothing MUST be sent again, and the person MUST be told that the record of this call couldn't be saved.

- **FR-014**: A damaged line in the Claude Code call record of a song MUST NOT make its readers refuse the whole record. The list of earlier sends and the evidence command `studio proof-d record` MUST use every line that can be read, MUST say that lines can't be read and that something may be missing, and MUST NOT call the result complete.

### Key Entities

- **Shared log**: a file with one line per event that more than one program may add to.
- **Cut-off line**: text after the last line end of a log that doesn't read as a whole line. If it does read as a whole line, it is a line that lacks only its line end.
- **Log lock**: the right to add to one log; one holder at a time; ends with its holder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 programs that add 200 lines each at the same time leave exactly 1600 whole lines; no line is lost, doubled or broken.
- **SC-002**: After a cut-off line, 100% of the lines added later by a writer of FR-007 stand whole on a line of their own, and the readers of the Claude Code call record show all of them (FR-014).
- **SC-003**: Two programs that race for a title's one correction leave exactly one correction in every one of 20 runs.
- **SC-004**: The time per line is measured before and after; a line without the shared step costs no more than before within 20%, and the extra cost of the shared step is reported.
- **SC-005**: A log written with fixed contents has the same bytes as before this feature.

## Assumptions

- All programs run on one computer in one user session, as for the other locks of the studio.
- Whether a damaged line is shown to the person belongs to the reader of each log (MG-4775 and MG-4776 for the two money-related logs). No part of the product reads the confirmation log back today.
- From this feature on, two programs no longer write over each other's lines in the record of paid Claude API requests (`calls.jsonl` of a song's API requests) (FR-001). A line added after a cut-off line is still glued to it and can't be read, and the request is still sent; MG-4776 closes this with the shared step. **MG-4774 never joins and is never released without MG-4776.** The proof budget moves with MG-4775, because its check changes too.
- Two programs that send for one data folder at the same time could still give two requests the same call number; MG-4776 takes the number under a lock that also covers the open line, and its test refuses doubled numbers.
- A chained log, where each line holds the hash of the line before, doesn't use the shared step unless its check refuses a cut-off end.
- The song record and the run decision log have their own rule (MG-4757): they refuse a broken log instead of starting a fresh line.
- Out of scope and only listed: a rollback of an old-style result folder without a lock (rest of H6), and ignored lock waits and the key file (H7).
- No connection, provider or secret is involved.
