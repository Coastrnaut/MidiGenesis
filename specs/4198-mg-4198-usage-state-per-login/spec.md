# Feature Specification: Usage state per login

**Feature Branch**: `feat/mg-4198-usage-state-per-login`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-4198 usage-state-per-login. Fault (research check of c1605ffea8, script a6.py cases
5a-5c): the shared usage state file midigenesis-claude-usage-shared-v3.json holds one login; login A gets a possible
model reply so its usage reads stop; login B reads normally and overwrites the file with its own record; login A then
starts again (1 reading, 1 song) though nobody cleared the stop; the failure count is lost the same way. AC-1: each
login keeps its own stop, failure count, last reading and extra-usage note (one state file per login); 5a-5c give 0
readings and 0 songs in 5c; planted fault: one shared record. AC-2: the failure count of A survives readings by B.
AC-3: an existing v3 file is taken over for the login it names, so a stop that stands today is never lost; a file that
can't be read or names no login stops readings, never taken as 'no stop'. AC-4: lanes of the same login still make
exactly one reading (the 60-lane test), also while another login reads. AC-5: the file name shows no account name or
address, only a hash (the existing login key, sha256 of the settings folder); Claude's own credential files are never
read. Planted stand-in only, no real reading, no send."

## Background

MG-3929 lets every run of one Claude Code login (one Claude Code settings folder) share one usage reading through a
state file in the share folder, and counts that login's failed usage reads. MG-4108 added the folder limit, the start
record of each read and the folder stop after a suspected model reply. The state file is one file for the whole share
folder, although its content names one login: when runs of a second login use the same share folder, the second
login's first write replaces the first login's record. Research (check of c1605ffea8, cases 5a-5c) showed the effect:
login A's suspected model reply stops A's reads; login B reads and replaces the file; A's next run reads and sends a
song although nobody cleared the stop. A's failure count is lost in the same way.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recommended option, recorded as a reversible lead decision.

- Q: Do usage reads of different logins still take turns on one machine, or may they run at the same time? → A: They
  still take turns (one machine-wide turn, MG-3773); only the state is kept per login.
- Q: What may a person do when a state file cannot be read? → A: Check the named file and then repair or remove it; the
  program never repairs, replaces or removes it on its own, and the message says so.
- Q: Does a factory run that is refused with `cli.usage.state_unreadable` stop for good or keep asking? → A: It pauses
  like the folder limit (MG-4108): the waiting run asks again at its usual interval, and each time no read starts until
  the file can be read again, so a repaired file lets it go on without a restart.
- Q: Is the takeover of the previous file recorded? → A: Yes, as one line in the share folder's start log ("state taken
  over from midigenesis-claude-usage-shared-v3.json"), with the login's 16 hex digits and no figure.

### Session 2026-12-23

Wording after the reader's check of round 2 (lead decision).

- Q: What holds the other lanes when the state file cannot take a stop or extra usage right now? → A: A small file beside
  it: `<state file>.stop` for a folder stop (MG-4108 FR-019), `<state file>.extra-usage` for extra usage. Every lane of the
  login reads both with the state.
- Q: What if the extra-usage file itself cannot be read? → A: It counts for as long as it is there. The pause names the file
  and says that a person can look at it and remove it.
- Q: Do the previous program's file and an unreadable state file also count when the person types the usage figures, so that no usage
  read takes place? → A: Yes. A studio send and every song of the Run page look at the stored state first (FR-011).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A stop of one login survives another login's reads (Priority: P1)

A person runs factory runs of two Claude Code logins (two settings folders) on one machine with `--auto-usage`. A usage
read of login A answers with text that looks like a model reply, so every usage read of A stops until a person clears
it. Runs of login B read their usage normally. A later run of login A still starts no usage read and sends nothing.

**Why this priority**: It is the fault research found: a stop that should hold until a person clears it was lost, and a
song was sent after it.

**Independent Test**: With the planted stand-in, one share folder and two settings folders: a lane of A gets the
model-reply report (1 read, paused); a lane of B gets a good report (1 read); a new lane of A is refused with the folder
stop and starts 0 reads.

**Acceptance Scenarios**:

1. **Given** login A's reads are stopped by a suspected model reply, **When** a run of login B reads its usage and
   writes its reading, **Then** a later run of login A is refused with the folder stop, starts no usage read and sends
   nothing (research cases 5a-5c: 0 readings and 0 songs in 5c).
2. **Given** both logins have state, **When** a person looks in the share folder, **Then** there is one state file per
   login, and each holds only its own login's record.
3. **Given** login A has recorded failed reads, **When** runs of login B read (well or badly), **Then** A's failure
   count, last reading, extra-usage note and folder stop are unchanged.

---

### User Story 2 - The state of today's file is never lost (Priority: P1)

A share folder already holds the state file of the previous program (`midigenesis-claude-usage-shared-v3.json`), which
may hold a folder stop, failures or extra usage for the login it names. The first run of that login with this program
takes that state over as its own; nothing it holds is dropped. A file that cannot be read, or names no login, stops
the reads instead of being taken for "no stop".

**Why this priority**: A stop standing today (for example after a suspected model reply) must not disappear with the
upgrade.

**Independent Test**: Plant a previous-program file with a folder stop for the stand-in's login: the lane is refused
with the folder stop and starts nothing; its own state file now holds the stop; the old file is byte-identical. Plant a
damaged file, or one with no login: the lane is refused with the unreadable-state reason and starts nothing. Plant a
file of another login: the lane reads normally.

**Acceptance Scenarios**:

1. **Given** the previous program's file names this login and holds a folder stop, **When** a run of this login reads
   its usage, **Then** it is refused with the folder stop, its own state file holds the stop and the failure count, and
   the previous file is left byte-identical.
2. **Given** the previous program's file cannot be read as a usage state (damaged, another schema, or no login named),
   **When** a run of any login without its own state file reads its usage, **Then** it is refused with a named reason
   that says which file and what a person can do, and no usage read starts.
3. **Given** the previous program's file names another login, **When** a run of this login reads its usage, **Then**
   the file is not used for this login and the run reads as usual.
4. **Given** a login's own state file exists but cannot be read as this login's state, **When** a run of that login reads
   its usage, **Then** it is refused with the same named reason, no usage read starts and the file is left as it is.

---

### User Story 3 - One reading per login, also with two logins at once (Priority: P2)

Many lanes of one login start at once while a lane of another login is reading. The lanes of the first login still
share exactly one usage read; the other login's read is counted for that login only.

**Why this priority**: The fix must not bring back the many reads that MG-3929 and MG-4108 removed.

**Independent Test**: 60 lanes of the stand-in's login and one slow-reading lane of a second login in one share
folder: the 60 lanes make exactly 1 read between them, the second login 1 read.

**Acceptance Scenarios**:

1. **Given** 60 lanes of one login and one lane of another login reading in the same share folder, **When** they all
   read their usage, **Then** the 60 lanes start exactly one usage read and all get its reading, and the other login's
   lane starts its own one read.

---

### Edge Cases

- A login has no own state file and there is no previous file: it starts with no state, as in a new share folder.
- The share folder is used by one login only: everything behaves as before, with the state in that login's own file.
- A login's own state file is being replaced at the moment it is read: the reader tries again for up to 2 seconds before
  it decides the file cannot be read.
- Several runs of one login take over the previous program's file at the same time: the takeover happens once, under
  the share folder's write lock; the others then see the login's own file.
- The previous program's file is kept: this program never writes, renames or removes it, so a run of the previous
  program on the same machine still finds it.
- The clearing command (`midigenesis_ws factory usage --clear-suspected`) clears only the stop in the login's own file
  (taking over the previous file first, if needed) and the stop file beside it; with an unreadable file it clears nothing
  and names the reason, also when the file becomes unreadable while the command waits for the write lock.
- Extra usage is reported while the state file is locked or damaged: FR-010. The note binds a lane whose own usage read
  or own reply is under way too, and goes into the state file when that lane next writes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each Claude Code login MUST have its own usage state file in the share folder, holding that login's last
  reading, failure counts, start record, folder limit, folder stop and extra-usage note; reading or writing the state of
  one login MUST never read into or change another login's file.
- **FR-002**: The state file's name MUST hold no account name, address or folder path: it is
  `midigenesis-claude-usage-state-v4-<first 16 hex digits of the login key>.json`, where the login key is the existing
  sha256 of the login's settings folder. Claude Code's own credential and settings files MUST never be read.
- **FR-003**: When a login has no own state file and the previous program's file
  (`midigenesis-claude-usage-shared-v3.json`) names that login, the first run of the login MUST take its content over as
  the login's own state, under the share folder's write lock, before it decides anything; the previous file MUST never
  be written, renamed or removed.
- **FR-004**: When a login has no own state file and the previous program's file cannot be read as a usage state
  (cannot be opened, damaged, another schema, or no login named, after retries for up to 2 seconds), every usage read of that login MUST be refused with
  the code `cli.usage.state_unreadable` and a message naming the file and what a person can do (check it, then repair or
  remove it); no read starts; a waiting factory run asks again at its usual interval. A file
  that names another login MUST be ignored for this login.
- **FR-005**: When a login's own state file exists but cannot be read as that login's state (cannot be opened, damaged,
  another schema, or another or no login named; after retries for up to 2 seconds), every usage read of that login MUST be refused with `cli.usage.state_unreadable`, no read starts, and the
  file MUST NOT be overwritten by any write of this program.
- **FR-006**: Usage reads of all logins on one machine MUST still take turns (MG-3773); lanes of one login MUST still
  share one reading as in MG-3929 and MG-4108 (the 60-lane tests keep their counts).
- **FR-007**: The clearing command MUST clear the folder stop in the login's own file only; with an unreadable state it
  MUST clear nothing and return `cli.usage.state_unreadable`.
- **FR-008**: The share folder's start log MUST name the login by the same 16 hex digits on each line, and nothing
  else about the account; a takeover of the previous file MUST be logged as one line there.
- **FR-009**: A reading taken from a song reply's rate-limit event MUST be written into the replying login's own file
  only, and MUST NOT be written when that file cannot be read.
- **FR-010** (reader's check of round 2): Extra usage that the login's own file cannot take MUST be written into the file
  beside it, `<state file>.extra-usage` (one line: the time and the lane number), and MUST stop every lane of the login
  for 24 hours from that time (`cli.usage.extra_usage`); an expired note is replaced by a new one. The one exception is a run of
  the command line's factory that goes by figures typed in (without `--auto-usage`): it looks at no stored hold, this note included,
  as MG-3929 amendment 001 decided (the factory command line behaves as before). A note whose time cannot
  be read counts for as long as the file is there: the pause MUST name the file and say that a person can look at it and
  remove it, and no time made up for it is written into the state file. If the note cannot be written, the lane that saw
  the extra usage MUST still stop, and the usage log gets one line that names the file.
- **FR-011** (reader's check of the joint branch): Before a studio send and before every song of the Run page that goes by figures
  typed in, the stored state MUST be looked at by the rules of FR-003 to FR-005: without an own state file, extra usage that the
  previous program's file notes for this login within the last 24 hours refuses the send (`cli.usage.extra_usage`); a state file that
  cannot be read, the previous one or the own one, refuses it (`cli.usage.state_unreadable`), also when it is locked between two
  looks. This look starts nothing and writes nothing; the takeover stays with the next usage read.

### Key Entities

- **Login state file**: one per login and share folder; the same content as the previous shared file (schema
  `mg.cli_usage_shared/3`, the login key inside), named by the login key's first 16 hex digits.
- **Files beside the state file**: `.stop` (MG-4108 FR-019) and `.extra-usage` (FR-010), only there while the state file could not
  take the note; no account name, address or figure in them.
- **Previous shared file**: `midigenesis-claude-usage-shared-v3.json`, read only, taken over once by the login it names.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In research's cases 5a-5c (two logins, planted stand-in), case 5c gives 0 readings and 0 songs; with one
  shared record (the planted fault) it gives 1 and 1.
- **SC-002**: After any number of reads by login B, login A's failure count is the same number as before them.
- **SC-003**: A folder stop in the previous program's file for a login is in force for that login's next run in 100% of
  takeovers; a damaged or login-less previous file gives 0 started reads.
- **SC-004**: 60 lanes of one login start exactly 1 usage read while another login reads in the same share folder.
- **SC-006**: With an extra-usage note that cannot be read, 0 usage reads start and every pause names the file; after the file
  is removed the login's next run is not held.
- **SC-007**: In a studio send or on the Run page, with typed figures and extra usage noted an hour ago in the previous program's file, or with that file or the own one
  damaged or locked, 0 programs start and the refusal has its code; a note older than 24 hours, or for another login, holds nothing.
- **SC-005**: No state file name contains the settings folder's path or any part of it.

## Assumptions

- The login key (sha256 of the settings folder path, MG-3929) stays the login's identity; 16 hex digits (64 bits) are
  enough to tell the logins of one machine apart.
- The content format of a state record is unchanged (schema `mg.cli_usage_shared/3`); only where it is kept changes.
- The previous program (the c1605ffea8 drop) reads only the old file name; running it beside this program on one share
  folder keeps the MG-4108 rule: neither program changes the other's file.
- Tests use the planted stand-in only: no real Claude Code read, no send, no credential read.
