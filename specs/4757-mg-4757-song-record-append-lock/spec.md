# Feature Specification: Two writers never break a song record

**Feature Branch**: `feat/mg-4757-4760-record-safety`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4757: two programs that add an entry to the same song record or run decision log at once both succeed and the log stays valid; a failed append leaves the log as it was; a lock that can't be had within a short time is refused clearly; a crashed holder never blocks; normal bytes identical; a broken record is never repaired." Source: finding 6 of the research sweep of 2026-12-25, confirmed by the lead in the code.

## Clarifications

### Session 2026-12-25

Autonomous run: reversible defaults recorded by the build agent, not owner approvals.

- Q: Does a second program wait for the first, or is it refused at once? → A: It waits, at most 5 seconds, then it is refused with nothing written (FR-002). An entry takes far less than that.
- Q: Are two programs of different users, sessions or computers kept apart? → A: Not by the lock. The length check (FR-004) refuses when the other line was already written; a remaining gap of an instant is accepted and named under Assumptions.
- Q: What happens to a log that was broken before this feature? → A: Nothing in the program (FR-008). The options for a person go to the owner as a proposal.
- Q: May the clean-up after a failed write remove text of another program? → A: Never. It cuts exactly the bytes that its own write put there, and only when they are the end of the file right after what was read; otherwise it leaves the file and says so (FR-005, FR-006). When its write put nothing there, it cuts nothing. (Made narrower on the same day after an outside check: "the beginning of the own line" also fits the half line of an older program.)
- Q: Does the header of a new song follow the same rule? → A: Yes, it gets its name only when nothing has that name (FR-009), because the entries hang on it.
- Q: What does a refused entry leave behind in a command with several steps? → A: Only the entry itself is refused; the message says "this entry was not added", not that nothing was written. `factory post` keeps the files of the attempt and the entries before the refused one. `factory deliver` writes the album files, the print store and the index first and its "delivered" entry last, so a refusal there leaves a delivered song whose record doesn't say so. Delivering again adds what is missing; that is MG-4777.

## User Scenarios & Testing *(mandatory)*

A song record holds one line per event (a send, a reply, a listening note and so on). A run folder holds a decision log of the same form. Each line carries a number and
the hash of the line before it, so a changed or missing line is noticed. Today two programs that add a line at the same moment both report success, but both lines
carry the same number. From then on the log is broken, and every later line is refused.

### User Story 1 - Two programs add an entry at the same time (Priority: P1)

A person writes a listening note in the Factory panel while a command in a terminal adds an event to the same song. Both entries are kept, in one order, and the record checks clean.

**Why this priority**: today the record is unusable afterwards, although both programs said that it worked.

**Independent Test**: let a second program add an entry between the moment the first one has read the log and the moment it writes.

**Acceptance Scenarios**:

1. **Given** a clean song record, **When** a second entry is added after the first program has read the log and before it writes, **Then** both succeed, both lines are in the log with different numbers, and the record checks clean.
2. **Given** a clean song record, **When** two programs each add many entries at the same time, **Then** every entry that was reported as added is in the log once and the record checks clean.
3. **Given** a run folder, **When** two decisions are recorded at the same time, **Then** both are in the decision log and it checks clean.
4. **Given** a song record that another program holds, **When** a person adds an entry with any factory command or in the Factory panel, **Then** each of them waits and then refuses with `factory.record_busy` in the same way.

---

### User Story 2 - A write that fails halfway changes nothing (Priority: P1)

The disk fills up while an entry is being written. The person sees that the entry was not added. After making room, the next entry is added normally.

**Why this priority**: today half a line stays in the log and every later entry is refused.

**Independent Test**: make the write fail after half of the line.

**Acceptance Scenarios**:

1. **Given** a log with entries, **When** the write of a new entry fails halfway, **Then** an error is reported, the log is byte for byte as before, and the next entry is added and the record checks clean.
2. **Given** no log yet, **When** the first entry fails halfway, **Then** no log file is left behind.
3. **Given** the unfinished part can't be removed either, **When** the error is reported, **Then** it says that an unfinished line is still in the file and names the file.

---

### User Story 3 - A record in use is refused clearly (Priority: P2)

Another program holds the record for longer than a few seconds. The person gets a message that the record is in use and that nothing was written, instead of a program that hangs.

**Why this priority**: it is rare, but without a limit it would look like a frozen window.

**Independent Test**: hold the record in another program and add an entry.

**Acceptance Scenarios**:

1. **Given** another program holds the record, **When** an entry is added, **Then** it is refused after the wait limit with the code `factory.record_busy`, and the log is unchanged.
2. **Given** the program that held the record was killed, **When** an entry is added, **Then** it is added; nobody has to remove anything by hand.

### Edge Cases

- The same folder is named in two ways (relative and absolute, or other letter case): both names count as one record.
- A program that does not know this rule (an older version) adds a line in between: the new entry is refused with `factory.record_busy` when the file has another length than was read; a line of another program is never cut off.
- The record was broken before: as today, nothing is appended and nothing is changed.
- Two programs write the header of the same new song at once: one succeeds, the other gets `factory.record_exists`; the header of the first is unchanged.
- The run folder does not exist yet when the first decision is recorded: it is made, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Adding an entry to a song record or a run decision log MUST read the log, work out the number and the previous hash, and write the line without any other entry being added in between by this version of the program on the same computer and in the same user session.
- **FR-002**: While another program is adding an entry, the program MUST wait for it, at most 5 seconds. After that it MUST refuse with `factory.record_busy`, say that this entry was not added, and not change the log.
- **FR-003**: A program that ended or crashed while adding an entry MUST NOT keep others waiting.
- **FR-004**: When the log's length just before the write differs from what was read, the program MUST refuse with `factory.record_busy` and change nothing.
- **FR-005**: When writing a line fails, the program MUST report the failure and put the log back to its earlier length; a log that did not exist MUST be gone again. It MUST remove only the bytes that its own write put there, and nothing when its write put nothing there or when other bytes stand before or after them.
- **FR-006**: When the unfinished line can't be removed, the message MUST say so and name the file.
- **FR-007**: The bytes of a line that is added normally MUST be the same as before this feature. Existing logs and their hashes stay valid.
- **FR-008**: A log that is already broken MUST NOT be changed or repaired; the refusal stays as it is.
- **FR-009**: A header MUST be written only when no header is there at the moment it gets its name; an existing header is never replaced (limit: Assumptions).
- **FR-010**: The rule MUST hold for every place of the program that adds an entry: the commands and the Factory panel.

### Key Entities

- **Song record**: the header file and the event log in a song folder.
- **Run decision log**: the decision lines of a run folder.
- **Record lock**: the right to add an entry to one log; one holder at a time; ends with its holder.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With two programs adding 100 entries each to one record at the same time, all 200 are in the log and the record has 0 problems.
- **SC-002**: After a write that failed halfway, the log is byte for byte the same as before, and the next entry succeeds.
- **SC-003**: A record that stays in use is refused within 6 seconds.
- **SC-004**: A log made with fixed times has exactly the bytes that the program wrote before this feature.
- **SC-005**: 0 places in the program, the Factory panel included, add a line to a song record or a run decision log without this rule.

## Assumptions

- All programs run on one computer in one user session, as today. Two computers that share a folder, and two sessions, are not kept apart by the lock; FR-004 catches most of these cases.
- Between the last look at the log and the cut, a program that doesn't know the lock can still add a line. That gap is an instant; the look and the cut follow each other directly.
- On a disk that can neither rename exclusively nor make a second name for a file, the header is made under its own name, only when that name is free. It never replaces another file; a program that ends in that instant leaves a part of the header, which is then refused and never completed.
- When the real path of a folder can't be found out, the lock is made from the path as given. Two names of that folder are then two locks, and FR-004 is what is left.
- On Linux and macOS the lock is a file in the temporary folder. A file that a program of another user left there can't be opened: the entry is refused, which is the "one user session" limit above.
- On Windows an append of the program before MG-4774 looks for the end of the file and then writes, so it can write over a line that an older program without the lock added in that instant. MG-4774 makes the append one step of the system; until both are joined, that gap stays.
- A power cut in the middle of a write can leave half a line. The record is then refused as broken (FR-008) and never repaired by the program. The person can copy the song folder, remove the unfinished last line in the copy with a text editor and check the copy with `factory record check`; every whole line stays valid.
- Wait limit: 5 seconds. An entry normally takes far less than that.
- Repairing logs that were broken earlier is out of scope. What a person can do about one goes to the owner as a proposal, not into the program.
- Reading a record (check, show) doesn't need the lock; a reader may see the log just before or after an entry.
- No connection, provider or secret is involved.
