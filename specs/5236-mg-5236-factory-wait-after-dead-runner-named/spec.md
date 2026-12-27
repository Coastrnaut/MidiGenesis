# Feature Specification: A dead runner's empty lock file blocks no usage reading

**Feature Branch**: `fix/5236-restart-wait` (from `prep/g10-4848-stop` at 219de4ee7d)
**Created**: 2026-12-27
**Status**: Draft
**Input**: MG-5236. When a song factory runner is ended in the instant in which it takes its turn to read the Claude Code usage, it leaves an empty lock file. The next run waits for a turn that nobody holds, up to 390 seconds per try, and says nothing.

## Background: what was seen

- The test that ends a runner and starts it again (`cli.factory_unsaved_two_jobs`) hung in 1 of 50 runs of the lead and in 1 of 81 repeats of this feature. A normal run takes about 19 seconds; a hanging one was ended by the test after 180 seconds.
- The second hang was recorded while it lasted (2026-12-27, 10:02:30 EST). The turn's lock file had 0 bytes and was written 14 ms before the restarted run began. No usage reading was under way: the count file of the stand-in for Claude Code shows two starts, and the third never came.
- The lock file is made first and gets its owner's name right after. A program that ends between these two steps leaves a file without an owner. Such a file was never taken for abandoned, however old it became.
- The real lock file lies in the computer's folder for temporary files, for every run of the login. So one leftover file stops the usage readings of every later run there, until somebody deletes it.

## Clarifications

### Session 2026-12-27

Unattended run. "Lead" marks the lead's rulings of this day; the others are the recommended, reversible defaults.

- Q: May a run take over an empty lock file on Linux and macOS, too? → A: No (lead: where the exclusion of a slow living program is not guaranteed, choose the safe side). Between making the file and holding it there is an instant without any protection there. The run waits as today. For the turn lock the line names the file, so a person can delete it; the guide names both files.
- Q: Should the owner be written aside and moved into place, so that no empty file can arise? → A: No (lead: only if the old and the new program still exclude each other). The lock file keeps its form, and the leftover file is dealt with when it is found.
- Q: Which locks does the rule hold for? → A: Every lock of the usage readings, from one shared piece of code (lead).
- Q: What if the file's time lies in the future? → A: The run watches the empty file for 5 seconds and then takes it, if nobody holds it.
- Q: Does the open start that a dead runner leaves in the shared record belong to this feature? → A: No; it changes the rules of the shared record. It is named as out of scope and belongs to MG-5242 (lead, ruling 460).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The next run goes on after a runner died (Priority: P1)

A person's song run is ended hard: the computer loses power, or the program is ended from outside. The person starts it again. The run must read the usage and go on by itself, whatever the dead run left behind.

**Why this priority**: An unattended batch otherwise stands still for hours, and nothing on the screen says why.

**Independent Test**: Put an empty lock file, 60 seconds old and held by nobody, where the turn is taken, and start one usage reading.

**Acceptance Scenarios**:

1. **Given** an empty lock file that is older than 10 seconds and held by nobody, **When** a run on Windows wants to read the usage, **Then** it takes the turn at once and reads.
2. **Given** an empty lock file that is a moment old and held by nobody, **When** a run on Windows wants to read the usage, **Then** it waits until the file is 10 seconds old and reads then, not before.
3. **Given** an empty lock file left by the program as it is today, **When** the repaired program starts, **Then** scenario 1 holds for it, too: the form of the lock file has not changed.
4. **Given** the same empty leftover file at the second lock, the one for writing the shared usage record, **When** a run on Windows writes the record, **Then** it takes that lock and leaves no lock file behind.

### User Story 2 - Two programs never read or send at once (Priority: P1)

A person runs two batches with one login. One of the two is slow and has made the lock file without having written its name into it yet. The other one must not take the turn away from it.

**Why this priority**: Taking a turn too early is worse than waiting: two programs could read or send at once, and that can cost money.

**Independent Test**: Let another program hold an empty lock file open for longer than 10 seconds and start one usage reading; count the starts.

**Acceptance Scenarios**:

1. **Given** a second program that has made the lock file, holds it open and has not written its name for longer than 10 seconds, **When** a run wants to read the usage, **Then** it does not take the turn; no reading starts while the other program holds the file, and the file is still there.
2. **Given** a lock file with the name of a living program, however old, **When** a run wants to read the usage, **Then** it waits as it does today.
3. **Given** Linux or macOS and an empty lock file, **When** a run wants to read the usage, **Then** it does not take the file away, because there the exclusion of a slow living program is not guaranteed; it waits as today, and the line of story 3 names the file.

### User Story 3 - The run says what it waits for (Priority: P2)

A person looks at the window of a run that does not move. One line says what it waits for.

**Why this priority**: Without the line, a waiting run looks like a hung one, and a person may end it.

**Independent Test**: Hold the turn from outside for longer than 5 seconds and read what the run prints.

**Acceptance Scenarios**:

1. **Given** a run that has waited 5 seconds for another usage reading, **When** it goes on waiting, **Then** it prints one line that says so and names the lock file.
2. **Given** a run whose turn comes within 5 seconds, **When** it reads the usage, **Then** no such line appears.
3. **Given** one wait of any length, **When** it lasts on, **Then** the line appears once for this wait, not again and again.

### Edge Cases

- The clock was set back, so the empty file's time lies in the future: its age says nothing. The run watches the file for 5 seconds; if it is still empty and held by nobody, it counts as abandoned. So a wrong clock never blocks for good.
- The clock was set forward, so a new empty file looks old: the file of a living program is still never taken, because the program holds it open.
- The time lies only a few seconds ahead: once the clock has passed it, the file has an age again, and FR-002 holds. In all this takes less than 15 seconds.
- The write lock is not free within 10 seconds, whatever the reason: the program writes the record without it, as it did before.
- A second waiting run takes the leftover file first: the lock then has an owner, and this run waits as today.
- The owner's name appears while a run watches the empty file: from then on the lock is treated as any other.
- Stop, Offline and Ctrl+C end the wait as they do today.
- The lock file cannot be made at all (folder not writable): as today, no turn is taken and the reading fails after the longest wait. The waiting line does not appear, because nobody else is reading.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On Windows, a lock file of the usage readings without a readable owner MUST count as abandoned when it is 10 seconds old or older, and the waiting program MUST then take the turn.
- **FR-002**: A lock file without a readable owner whose age is below 10 seconds MUST be waited for.
- **FR-003**: A lock file that a living program holds open MUST never be removed, whatever its age, its time or its content.
- **FR-004**: As long as the time of a lock file without a readable owner lies in the future, FR-002 does not hold for it, and it MUST count as abandoned after the waiting program has watched it for 5 seconds without a change of its state.
- **FR-005**: A lock with a readable owner MUST be treated exactly as before: abandoned only when that program is no longer alive.
- **FR-006**: The rule MUST hold for both locks of the usage readings, the one for the turn and the one for writing the shared record, at every place that takes them, from one shared piece of code.
- **FR-007**: The form and the names of the lock files MUST stay as they are, so that a program from before this repair and a repaired one still exclude each other.
- **FR-008**: On Linux and macOS a lock file without a readable owner MUST NOT be taken away; the run waits as today.
- **FR-009**: After 5 seconds of waiting for another usage reading, a song factory run MUST print one line that says what it waits for and names the lock file; once per wait, and only then. When it waits for a reading that a run has started and not ended, and no lock file is there, the line names none. The line goes to the same place as the run's other notices, not into its results.
- **FR-010**: Nothing else may change: how long a run waits at most, how a failed wait is reported, what is written into the shared record, and what is sent.

### Out of scope, by name

- The write lock keeps others out for at most 10 seconds; after that a waiting program writes without it, so a change can be lost when a living program holds it for longer. This is older than this feature and starts no second reading. It belongs to MG-4927.
- On Linux and macOS a leftover file at the write lock costs 10 seconds at every write and is not named on the screen.
- A runner that died during a running usage reading leaves an open start in the shared record; the next run waits up to 330 seconds until that start counts as failed. Comparing the process id and the start time there is a change of the shared record's rules, and belongs to MG-5242. The line of FR-009 also appears in that wait.
- Writing the waiting line into events.log: MG-5242, too.
- Linux and macOS: taking the empty file away there (see FR-008).
- A full disk: a program that can make the lock file, but not write its name into it, keeps the empty file open until it ends, and no other program reads in that time. This is as before.

### Key Entities

- **Turn lock**: the file `midigenesis-claude-usage.lock`; only its holder starts a usage reading.
- **Write lock**: the file `midigenesis-claude-usage-shared.lock`; it is held while the shared usage record is written, but a program that has waited 10 seconds writes without it.
- **Owner**: the program named inside a lock file. A file has no readable owner when it is empty or its first line is no process id, for example when a power loss left zeros in it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With an old leftover empty file, a usage reading starts by itself within 30 seconds, also on a busy computer, instead of after 390 seconds or never.
- **SC-002**: With an empty file that a living second program holds for 12 seconds, no reading starts in that time.
- **SC-003**: The kill-and-restart test is green in 150 of 150 repeats, each under 60 seconds.
- **SC-004**: The tests that were green before stay green, without a change to what they expect.

## Assumptions

- 10 seconds is the lead's figure (27 December). Making the file and writing the name take less than a millisecond, so 10 seconds is far above anything a working program needs.
- The 5 seconds for a file time in the future are an own choice, reversible: the write lock waits at most 10 seconds, so the watch must be shorter than that.
- The 5 seconds until the waiting line appears are an own choice, reversible: a usual reading by another run ends sooner.
- The words of the waiting line are a proposal. They stay marked for the owner.
- No real Claude Code is started and nothing is sent in any test; the stand-in is used.
