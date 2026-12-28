# Feature Specification: A running studio stays marked as running for as long as it runs

**Feature Branch**: `feat/mg-5306-running-studio-mark`

**Created**: 2026-12-28

**Status**: Draft

**Input**: MG-5306, found by the outside reader of the join for gate 14 (closeout/converge-4803-g14.md) and given by the
lead: "on Windows the mark's lock belongs to a Qt pool thread that ends after 30 s, so a running studio soon looks ended; the
lock must be taken on a thread that lives as long as the program. With it: any other file name in running/ stops give-backs for
good without a word; read the folder only when there is something to give back; tidy in markStudioRunning." MG-5284 (ruling 508)
names this feature as its predecessor.

## Background

When a studio sends a request to the Claude API, it first books the worst-case cost of that request against the cost limit
(the reservation), and then writes the request's opening line in the song's call record. A studio that stops between those two
writes leaves an amount booked for a request that was never sent. MG-5277 (part of MG-4803, ruling 495) gives such an amount
back at a later opening of the song, but only when the reservation is older than the start of every studio that is still
running. For that, a studio marks itself as running before its first reservation in a folder: a file named
`<start time>-<token>.run` in the folder `running`, and a lock of the operating system named after the token. The lock goes when
the studio's process ends, so a file whose lock is free belongs to a studio that has ended.

Four faults, all found by reading the code at the join for gate 14 (13db756493); none was seen in a run:

1. **The mark goes away while the studio runs (Windows).** On Windows such a lock belongs to the thread that took it, and it is
   let go when that thread ends. The studio marks itself inside its send, and the send runs on a thread of a shared pool that
   ends after 30 seconds without work. From then on another studio reads the lock as free and the running studio as ended. A
   reservation that must stay booked can then be given back, and MG-5284 would give a taken answer back while the studio that
   took it still runs.
2. **A stray file stops every give-back for good.** Any file in `running` whose name is not a run file's name makes the reading
   give up, at every opening, with no word to anyone.
3. **The folder is read for nothing.** At every opening of a song, the folder and the lock of every run file in it are read even
   when nothing could be given back.
4. **Files of ended studios pile up.** They are removed only beside a give-back, which is rare.

## Clarifications

### Session 2026-12-28

- Q: Which thread holds the lock? → A: One thread of the studio's own that is started with the first mark and lives until the
  program ends. It takes the lock when asked and never lets it go; the process's end lets it go. Every studio process marks
  itself at most once per folder, as before.
- Q: What happens to a stray file in `running`? → A: It is passed over: it does not count as a running studio, it is never
  removed, and the give-back goes on. A studio only ever writes run files there, and a studio that is still writing its own run
  file started after every reservation that could be given back at that moment, so passing over a name that isn't a run file's
  can never give back too much.
- Q: Is a stray file named to the person? → A: No. Nothing the person can do follows from it, and the notice stays as it is.
- Q: When are the files of ended studios removed? → A: Beside a give-back, as before, and also when a studio marks itself (a
  send, which writes anyway). An opening that gives nothing back still writes nothing (MG-4716 SC-001).
- Q: What if the folder `running` can't be read, or the lock of a run file can't be created? → A: As before: nothing is given
  back at that opening.
- Q: Does the thread that holds the mark run on every platform, or on Windows only? → A: On every platform, one way for all
  (recommended: no platform branch in the route; on Linux and macOS it changes nothing a person can see).
- Q: Which names count as a run file's name? → A: Only `<start time>-<token>.run`, where the start time is 1 to 18 digits and the
  token is not empty. Any other name, also one that ends in `.run`, is passed over like a stray file.
- Q: What if the thread that holds the mark can't be started? → A: As when the lock can't be taken now: the studio is left
  unmarked, its send goes on as before, and the next send tries again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A running studio keeps its booked amounts booked (Priority: P1)

Two studios work on songs in the same folder. One of them stopped between booking a request and writing its opening line. The
other has been running since before that booking, and its last send was more than 30 seconds ago. When a third studio opens the
song, the amount stays booked, because a studio that started before it still runs.

**Why this priority**: It is the money rule of ruling 495, and MG-5284 rests on the same mark for taken answers.

**Independent Test**: A child studio marks itself on a thread that ends right away, then keeps running; a request is booked and
stopped after that; the opening gives nothing back while the child runs, and gives the amount back once it has ended.

**Acceptance Scenarios**:

1. **Given** a studio that marked itself on a thread that has ended since, and still runs, and a reservation without an opening
   line made after that studio's start, **When** the song is opened, **Then** nothing is given back and nothing is written.
2. **Given** scenario 1, **When** that studio has ended and the song is opened again, **Then** the amount is given back once.

---

### User Story 2 - A stray file doesn't stop the give-back (Priority: P2)

Someone or something puts a file with another name in the folder `running`. A request of an ended studio was never sent.

**Why this priority**: Without it one stray file keeps every such amount booked for good, with no word.

**Independent Test**: Plant a file `notes.txt` in `running` next to the run file of an ended studio; the opening gives the
amount back and leaves `notes.txt` where it is.

**Acceptance Scenarios**:

1. **Given** a file in `running` whose name is not a run file's name, and a reservation without an opening line of a studio that
   has ended, **When** the song is opened, **Then** the amount is given back once and the stray file is still there, unchanged.

---

### User Story 3 - The folder is read only when needed, and kept tidy (Priority: P3)

**Why this priority**: Less work at every opening, and no pile of old files.

**Independent Test**: A studio that marks itself removes the run files of ended studios and keeps those of running ones. That the
folder isn't read when nothing could be given back has no effect a test can see (scenario 1 passes before and after); it is
checked by reading the code.

**Acceptance Scenarios**:

1. **Given** a song with no reservation that could be given back and a folder `running` that can't be read, **When** the song
   is opened, **Then** the opening goes on as usual and nothing is written.
2. **Given** the run file of an ended studio and the run file of a running studio in `running`, **When** a studio marks itself
   there, **Then** the ended studio's file is gone, the running studio's file is there, and so is the new studio's own.

### Edge Cases

- A studio that is in the middle of writing its own run file: whatever name that file has for a moment, it is passed over or
  counted; both are safe, because that studio's start is later than every reservation that could be given back at that moment.
- A run file whose lock can't be created by the system: nothing is given back at that opening, as before.
- A studio whose mark couldn't be taken, whose holding thread couldn't be started, or whose run file couldn't be written: it is
  left unmarked and tries again at its next send, as before.
- A file named like `x.run` or `-abc.run` (no start time): passed over like a stray file (FR-002).
- The lock was taken but the run file couldn't be written: the studio is unmarked, and that token's lock stays held until the
  process ends. No file names it, so no one looks for it; the next send draws a new token.
- Removing the file of an ended studio fails: it stays and is looked at again later.
- A process number used again by another program changes nothing: the mark never uses process numbers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A studio's running mark MUST stay valid for as long as the studio's process runs, whichever thread asked for it and
  whether or not that thread still exists, on every platform in the same way.
- **FR-002**: The reading of the folder `running` MUST pass over every file whose name is not a run file's name
  (`<start time of 1 to 18 digits>-<token>.run`, token not empty): it neither counts as a running studio nor stops the
  give-back, and it is never removed.
- **FR-003**: An opening MUST read the folder `running` and its locks only when at least one reservation could be given back
  apart from the start-time rule.
- **FR-004**: When a studio marks itself in a folder, it MUST remove the run files of the studios there that have ended, and
  leave every other file.
- **FR-005**: An opening that gives nothing back MUST write nothing (MG-4716 SC-001); the run files of ended studios are removed
  at an opening only beside a give-back that was written, as before.
- **FR-006**: No words that the person sees change.

### Key Entities

- **Run file**: `<start time in ms>-<token>.run` in the folder `running`; the token is random for each studio.
- **Running mark**: the run file and the lock named after its token, held until the studio's process ends.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A studio that marked itself on a thread that ended keeps its reservations' rule in force while it runs: 0 amounts
  given back in User Story 1, scenario 1, on Windows.
- **SC-002**: A stray file in `running` stops 0 give-backs (User Story 2) and is removed 0 times.
- **SC-003**: An opening with nothing to give back looks at the folder `running` 0 times (User Story 3, scenario 1), checked by
  reading the code, since it changes nothing a test can see.
- **SC-004**: After a studio marks itself, 0 run files of ended studios remain in that folder (User Story 3, scenario 2).

## Assumptions

- The threads of the shared pool end after 30 seconds without work (Qt's default), so the fault shows only on Windows, where a
  lock belongs to a thread. On Linux and macOS the lock belongs to the open file and the tests pass there before and after.
- Tests are written first. No planted fault is put into a finished tip without the owner's own yes; a test that is red on the
  code before its fix shows that.
- The feature sits on the join for gate 14 (branch feat/mg-4803-4666-g13, 13db756493), where MG-5277 lives.
- MG-5284 (ruling 508) depends on this feature and names it as its predecessor. MG-5305 (the usual recovery file of a running
  window) is not related.
