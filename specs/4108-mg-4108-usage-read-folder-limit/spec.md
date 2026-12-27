# Feature Specification: Usage-read limit for the whole share folder

**Feature Branch**: `feat/mg-4108-usage-read-folder-limit`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4108 usage-read-folder-limit: a limit on Claude Code usage reads for the whole share
folder (one login's shared reading file, MG-3929), so --auto-usage can be turned on. (1) After 8 failed usage reads in
a row, no read for 30 minutes, then one single read; if that fails, the next 30 minutes begin at once. (2) Only a
successful usage read sets the count to zero; a reading taken from a song reply's rate-limit event is used as before
but does not reset it. (3) Before each read the lane writes 'read N started at T' into the shared file; if that cannot
be written, nothing is started and the lane pauses with its own named reason; a lane that dies during a read has
thereby counted as a failure; this replaces the untrusted-marker rule of MG-3929. (4) A suspected model reply stops the
whole folder at the first one, until a person clears it. Every pause names the reason, the number of failures, when
the next read is due and what a person can do."

## Background

MG-3929 lets every run of one Claude Code login share one usage reading through a file in a share folder, and counts
the failed usage reads of the login so that each run is charged for the failures of the others. Its spec records the
gap this feature closes: while every read fails and runs keep arriving, the folder starts one read per 60 s hold, about
60 an hour, with no other limit, and a suspected model reply (the usage command possibly sent to the model as a
prompt) is recorded like any other failure, so another run starts the same command after the hold. `--auto-usage`
stays off until this feature passes (research ruling, relayed by the lead on 2026-12-22).

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recommended option, recorded as a reversible lead decision.

- Q: Below the eighth failure, do MG-3929's 60 s hold and four tries per run still apply? → A: Yes, unchanged; the
  folder limit only adds the 30-minute wait from the eighth failure in a row.
- Q: How does a person clear the folder stop after a suspected model reply? → A: With `midigenesis_ws factory usage
  --clear-suspected`, run with the same Claude Code settings as the runs (the same login and share folder); it removes
  only the stop, writes one log line (time, failures in a row), starts nothing and leaves the failure count as it is.
- Q: Does a start record counted after a dead lane, or a suspected model reply, count toward the eight in a row? → A:
  Yes, each counts as one failure like any other; a suspected model reply also sets the folder stop.
- Q: While the 30-minute wait or the folder stop holds, may a lane still use a reading? → A: Yes: a valid shared
  reading (at most 300 s old and not older than an open or counted start record) or the lane's own reply reading is used
  as before; the limit and the stop only prevent starting a usage read.
- Q: Where does a person see the pause? → A: In the run's pause line and usage log (factory) and in the studio's
  existing usage-failure text, which shows the code and message; no new screen.

### Session 2026-12-23

Wording after the reader's check of round 2 (lead decision); the behaviour is the one already in the code.

- Q: Where does a folder stop go when the login's state file cannot take it? → A: Into a small file beside it (the state
  file's name plus `.stop`), which every lane of the login reads with the state. If that file cannot be written either,
  the run that saw the suspected reply stops its own usage reads and says that other runs may go on until a person acts.
- Q: Is a damaged state file still ignored, with a fresh read allowed? → A: No. MG-4198 FR-005 replaced that: no read
  starts, and the pause names the file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Failing reads stop after eight (Priority: P1)

A person runs many factory runs of one Claude Code login with `--auto-usage`. Claude Code's usage report keeps
failing (no answer, an exit code, no figures). After the eighth failed read in a row the folder starts no read for 30
minutes, whatever the number of runs that arrive; then exactly one read starts. If it fails, the next 30 minutes begin
at once; if it succeeds, the count is zero again and the runs go on as before.

**Why this priority**: Without it a failing report is started about once a minute for as long as runs keep arriving,
which is the reason `--auto-usage` stays off.

**Independent Test**: With a made-up clock and the planted stand-in that always fails, lanes keep arriving; count the
starts: 8, then none for 30 minutes, then 1; make that one fail: none for another 30 minutes; make the next succeed:
the count is 0.

**Acceptance Scenarios**:

1. **Given** a folder with no failed read, **When** lanes keep arriving and every read fails, **Then** exactly 8 reads
   start, and every later lane pauses naming the folder limit, the 8 failures, the time the next read is due and what
   a person can do.
2. **Given** the 30 minutes after the eighth failure have passed, **When** lanes arrive, **Then** exactly one read
   starts.
3. **Given** that one read fails, **When** lanes arrive during the next 30 minutes, **Then** no read starts and the
   pause names 9 failures and the new due time.
4. **Given** that one read succeeds, **When** the next lane looks, **Then** the count is 0 and it uses the reading.
5. **Given** a count of 5 failures, **When** a song reply's rate-limit event gives a reading, **Then** the reading is
   used as before and the count stays 5.

---

### User Story 2 - A suspected model reply stops the whole folder (Priority: P1)

A usage read answers with text that looks like a model reply, so the usage command may have reached the model as a
prompt. The first such answer stops every usage read of the folder until a person clears the stop; no other run
starts the command again, also not after 24 hours.

**Why this priority**: Each repeat may be a send the person did not approve.

**Independent Test**: 60 lanes with the stand-in answering with a model-like reply: exactly 1 start; the clock moved on
by 24 hours: still 1 start; after a person clears the stop, one read may start.

**Acceptance Scenarios**:

1. **Given** 60 lanes and a stand-in that answers like a model, **When** they all need a reading, **Then** exactly one
   read starts and every lane pauses with `cli.usage.reader_model_reply_suspected`, naming the folder stop and how to
   clear it.
2. **Given** the stop is recorded, **When** the clock moves on by 24 hours and lanes arrive, **Then** no read starts.
3. **Given** the stop is recorded, **When** a person runs `midigenesis_ws factory usage --clear-suspected` (with the
   run's own Claude Code settings), **Then** the stop is removed, the clearing is logged, and the next lane may read.

---

### User Story 3 - Every read is announced before it starts (Priority: P2)

Before a lane starts a usage read it writes "read N started at T" into the shared file. A lane that cannot write that
record starts nothing and pauses with its own named reason. A lane that dies during a read leaves its start record
behind, and once the read limit has passed that record counts as one failure.

**Why this priority**: It replaces MG-3929's untrusted-marker rule with one plain rule: no read without a record, and
no record lost when a lane dies.

**Independent Test**: A read-only shared file: 0 starts, and the pause names the unwritable record. A start record
without an end, older than the read limit: the count goes up by one and the next lane may read.

**Acceptance Scenarios**:

1. **Given** the shared file cannot be written, **When** a lane needs a reading, **Then** nothing is started and the
   lane pauses with `cli.usage.start_record_unwritable`, naming the file and what a person can do.
2. **Given** a start record whose read limit has not yet passed, **When** another lane looks, **Then** it waits and
   starts no read.
3. **Given** a start record whose read limit has passed with no end, **When** another lane looks, **Then** the record
   counts as one failure (once only), and the usual rules decide whether that lane may read.

---

### Edge Cases

- The login's state file exists but is damaged, of another schema or cannot be opened: no usage read starts and the pause
  names the file (MG-4198 FR-005). A missing file is a login with no state yet: a read may start once its start record
  is written.
- A folder stop cannot be written into the state file, or the state file cannot be read when the read ends: FR-019.
- A start record dated in the future (more than 60 s): treated as untrusted and ignored; a fresh start record replaces it.
- A failure and a successful read both written in the same second: the later write decides; the count and the start
  record number keep them apart.
- The 30-minute wait, the read limit and the hold are compared with the recorded times by the clock of the lane that
  looks; a lane whose clock is earlier than the recorded due time waits until that time.
- A suspected model reply during the single read after a 30-minute wait: the folder stop, not another 30 minutes.
- Lanes of the /2 drop and of this program in one share folder: each version uses only its own file, so the older
  program never overwrites the /3 file and its stop; the older program's reading is never used here (FR-016).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The folder MUST count failed usage reads in a row; after the eighth it MUST start no read for 30 minutes
  from that failure, then allow exactly one read; a failure of that read MUST begin the next 30 minutes at once.
- **FR-002**: Only a successful usage read MUST set the count to zero; a reading from a song reply's rate-limit event
  MUST be used as before and MUST NOT change the count.
- **FR-003**: Before each usage read the lane MUST write a start record (its number N and time T) into the shared file
  under the write lock; if the record cannot be written, the lane MUST start nothing and pause with
  `cli.usage.start_record_unwritable`.
- **FR-004**: A start record without an end whose read limit (the route's usage read limit, 300 s by default, plus
  30 s) has passed MUST count as one failure, once.
- **FR-005**: While a start record is open and its read limit has not passed, no other lane of the folder MUST start a
  read.
- **FR-006**: A suspected model reply MUST stop every usage read of the folder at the first one, with no expiry, until
  a person clears it with `midigenesis_ws factory usage --clear-suspected`; the clearing MUST be logged.
- **FR-007**: Every pause MUST name the reason (its code), the number of failures in a row, when the next read is due
  (or that a person must clear the stop) and what a person can do.
- **FR-008**: The folder limit's pause MUST use the code `cli.usage.folder_limit`; the run's own retry loop MUST NOT
  retry it (the run pauses at once and sends nothing).
- **FR-009**: The start record replaces MG-3929's 300 s rule for the untrusted marker: no lane uses a reading older
  than an open or counted start record; the marker only sets aside the reading of a lost write and is removed by the
  next write of the file (every read's start record), so it never lets a read start without a record.
- **FR-011**: Below the eighth failure in a row, MG-3929's 60 s hold and four tries per run MUST apply unchanged;
  a counted dead-lane record and a suspected model reply MUST each count as one failure.
- **FR-012**: The clearing command MUST remove only the folder stop of its login, log it (time, failures in a row),
  start nothing, send nothing and leave the failure count unchanged.
- **FR-013**: During the 30-minute wait or the folder stop a lane MUST still use a valid reading (shared, at most 300 s
  old and not older than an open or counted start record, or its own reply's); only starting a usage read is stopped.
- **FR-014**: The start record and the start log MUST hold only numbers, times, a lane number and a process id: no
  report text, key, token, path or account name.
- **FR-015**: The feature MUST never send a prompt or resend a song, and MUST never start the usage command except
  under these rules; the studio route and the factory MUST follow the same rules, as both read usage through the
  same route.
- **FR-016**: The /3 shared file MUST have a file name of its own, and the program MUST never read or write the /2
  drop's file (`midigenesis-claude-usage-shared.json`), so an older program can never erase the folder stop or the count.
- **FR-017** (research check of 9cf024f13f): The end of a usage read MUST read the shared file at the time the read
  ended, never at the time it began, so a note another lane wrote during a long read (extra usage, a rejection) is kept,
  and the lane MUST then go by what the file says (a newer or rejecting reading, extra usage), not by its own figure.
- **FR-018** (research check of 9cf024f13f): A time in the shared file more than 60 s ahead of the reader's clock MUST
  NOT drop a note that stops sends or reads (extra usage, a rejecting reading, a failure, a start record, a due time):
  it counts from the reader's clock; only an allowed reading dated ahead is dropped. Such a file MUST be written back
  once with the shortened times, so a due time far ahead runs out 30 minutes later instead of moving with every look.
- **FR-019** (reader's check of round 2): A folder stop that the state file cannot take MUST be written into the file
  beside it, `<state file>.stop` (one line: the time and the lane number). While that file exists it MUST count as the
  folder stop for every lane of the login, also for a lane whose own usage read is under way, and only the clearing
  command removes it. If neither file can be written, the run MUST start no further usage read, and its pause MUST name
  both files, the failures in a row and that other runs of the login may go on reading until a person acts.
- **FR-010**: The real program is never run by the tests; all tests use the planted stand-in and a made-up clock.

### Key Entities

- **Shared reading file** (MG-3929, new schema version): the reading, the failures in a row, the last good read, the
  open start record (number, time, lane), the folder stop for a suspected model reply (time, lane), the time the next
  read is due.
- **Stop file**: `<state file>.stop`, only there while a folder stop could not be written into the state file; the time and
  the lane of the suspected reply. Extra usage has a file of its own beside the state file (MG-4198 FR-010).
- **Start record**: "read N started at T" by one lane; closed by that lane's result, or counted as a failure once its
  read limit has passed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With every read failing and lanes arriving all the time, exactly 8 reads start before the first 30-minute
  wait, none during it, and exactly 1 after it; a failure of that one gives another 30 minutes with no read.
- **SC-002**: After a successful read the count is 0; a reply's reading leaves it unchanged.
- **SC-003**: A read-only shared file gives 0 starts, and every lane pauses with the unwritable-record reason.
- **SC-004**: One suspected model reply with 60 lanes gives exactly 1 start, also 24 hours later; after the clearing
  command one read may start.
- **SC-005**: A lane that dies in a read counts as exactly one failure once the read limit has passed.
- **SC-007**: A read that takes 66 s, with another lane writing extra usage or a five-hour rejection 63 s in: that lane
  and every later lane refuse the send, and no later lane starts a read. A due time ten days ahead runs out 30 minutes
  after the first look.
- **SC-008**: With a state file that cannot be written at the end of a suspected read, a second lane an hour later starts 0
  reads; after the clearing command the stop file is gone. With the stop file blocked too, the same run starts 0 further
  reads.
- **SC-009**: After successful, failed and suspected reads, the start record and every line of the start log hold 0 report texts, keys,
  tokens and account names (FR-014).
- **SC-010**: With a /2 file in the share folder, that file is byte for byte the same after reads and after the clearing command, and its
  figures are used 0 times (FR-016).
- **SC-006**: Every pause line names its code, the failures in a row, the due time or the clearing step, and an action.

## Assumptions

- The thresholds are fixed by the research ruling: 8 failures, 30 minutes, one single read; they are constants, not
  settings.
- The clearing command works on the same login the run uses (its Claude Code settings folder) and the same share
  folder; it starts nothing and sends nothing.
- MG-3929's 60 s hold and four tries per run stay as they are below the eighth failure.
- The schema of the shared file moves to version 3, in a file of its own name (`midigenesis-claude-usage-shared-v3.json`;
  lead review 2026-12-22): a program of tonight's /2 drop reads only the old name and would take a /3 file for none,
  then read and overwrite it, erasing the folder stop. This program never reads or writes the old file, so lanes of both
  versions keep separate counts; the README says lanes of both versions should not share a login.
- `--auto-usage` stays off until this feature passes; this spec does not turn it on.
