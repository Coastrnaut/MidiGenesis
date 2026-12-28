# Feature Specification: Off Windows, two programs of one person always see each other's lock

**Feature Branch**: `platform/macos-arm64` (from `main` 06b817af03)
**Created**: 2026-12-27
**Status**: Draft
**Input**: MG-5233. On macOS and Linux a program that writes to a shared file first takes a named lock. The lock is a small file in the folder for temporary files, and a setting of the program's surroundings (`TMPDIR`) decides which folder that is. Two programs of one person with different settings take two different locks and may write at the same time.

## Background: what was seen

- Found on the Mac on 2026-12-26 (docs/lab/macos.md, commit 226176cf29) by `cli.factory_deliver`: the test held the lock of a shared log, and the program under test wrote to that log anyway, because its folder for temporary files was another one.
- The lock guards the shared logs, the spending record, the decisions beside guarded files, the delivery stores, the settings file for Claude Code, the exchange of a finished song folder and the experiment lease.
- The setting differs in ordinary life: a terminal, a scheduled job, a remote login and a tool that starts programs in its own temporary folder can each have their own.
- Found while testing this change on 2026-12-27: a program that waits gave up after losing the lock 100 times in a row. With five programs that took turns, this happened in 8 of 100 test runs. The class did this before, too.
- No damage is known. Windows doesn't have this fault, because its locks have no folder. It has a limit of its own: there the locks hold only among programs of one login session. That is old and belongs to MG-5254.

## Clarifications

### Session 2026-12-27

Unattended run. "Lead" marks the lead's rulings of this day; the others are recommended, reversible defaults.

- Q: What about a lock that a program from before this change still holds in the temporary folder? → A: It is respected wherever the new program can find it: in the new program's own folder for temporary files (lead: respect it, or name it as a limit). An older program with another setting stays unseen, as it was before; that is a named limit.
- Q: Which folder on macOS? → A: The folder that the system itself keeps for each user, asked from the system and not from the setting. Its files are not cleaned away by age, unlike those in the user's temporary folder.
- Q: Which folder on Linux? → A: A private folder in `/tmp` with the user's number in its name. Not in the home folder: that can lie on a network drive and be shared by several computers, and the lock is meant for one computer.
- Q: What if the lock folder can't be used, for example because it belongs to someone else? → A: The lock can't be made, and the program says so as it does today. It never falls back to another folder, because then two programs could again miss each other.
- Q: Are the locks of the Claude Code usage readings meant, too? → A: No. They are other lock files with their own rules (MG-5236), and lie in the folder of the shared usage record. Named as out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two programs never write at once (Priority: P1)

A person runs the studio from the desktop and a song batch from a terminal or a scheduled job. Both write to the same log and the same spending record. Whatever the surroundings of the two programs look like, one waits for the other.

**Why this priority**: The lock is there to protect records, among them what was spent. A lock that the other program doesn't see protects nothing.

**Independent Test**: One program holds a named lock; a second program with another temporary folder asks for the same lock.

**Acceptance Scenarios**:

1. **Given** a program that holds a named lock, **When** a second program of the same user with another `TMPDIR` asks for that lock without waiting, **Then** it is told that the lock is taken.
2. **Given** the same two programs, **When** the first one releases the lock or ends in any way, **Then** the second one gets it.
3. **Given** a program whose `TMPDIR` is not set, or names a folder that doesn't exist, **When** it asks for a free lock, **Then** it gets it, and other programs see it.

### User Story 2 - An older program still running is respected (Priority: P1)

A person updates MidiGenesis while an older program is still at work, such as a long song batch. The new program must not write into what the old one has locked.

**Why this priority**: Without this rule the update itself would open the gap that the feature closes.

**Independent Test**: Hold a lock file of the old kind in the temporary folder and ask for the same lock with the new program.

**Acceptance Scenarios**:

1. **Given** an older program that holds the lock in the temporary folder, **When** a new program with the same temporary folder asks for that lock without waiting, **Then** it is told that the lock is taken, and it holds nothing afterwards.
2. **Given** the same, **When** the new program waits for the lock, **Then** it gets it once the older program lets go.
3. **Given** a new program that holds the lock, **When** an older program with the same temporary folder asks for it, **Then** the older program is kept out.

### User Story 3 - A folder that can't be trusted is not used (Priority: P2)

Several people use one computer. Nobody can make another person's programs work without a lock, or write through a link that was planted in the shared temporary folder.

**Why this priority**: A lock in a place that others may change is no protection; but this needs a second, hostile person on the same computer.

**Independent Test**: Put a link, a file, or a folder that others may write to where the lock folder belongs, and ask for a lock there.

**Acceptance Scenarios**:

1. **Given** a link, an ordinary file or another user's folder in the place of the lock folder, **When** a program asks for a lock, **Then** the lock can't be made, the program does what it does today in that case (see "Out of scope"), and nothing is written through the link.
2. **Given** a lock folder of the user's own that others may write to, **When** a program asks for a lock, **Then** the lock can't be made.

### Edge Cases

- The lock folder is removed while no lock is held: the next program makes it again.
- The lock folder or a lock file is removed while a lock is held (by hand or by a cleaning tool): a second program could then take the same lock. This is as before and stays a named limit.
- Two programs make the lock folder in the same instant: both go on, and only one gets the lock.
- The temporary folder can't be written to, so no older program can hold a lock there: this alone doesn't stop the new program.
- The system runs out of locks or of open files: the lock could not be made; this is not reported as "taken".
- A link lies where the old lock file belongs: see "Out of scope".
- The new and the old place are the same folder: one lock file is enough, and the program doesn't lock itself out.
- A program ends hard while it holds the lock: the lock is free at once; an empty file may stay behind and blocks nobody.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Off Windows, two programs of the same user on the same computer that ask for a lock of the same name MUST exclude each other, whatever the settings of their surroundings are.
- **FR-002**: The lock folder MUST be the same for every program of one user on one computer, and MUST NOT depend on `TMPDIR` or any other setting of the surroundings.
- **FR-003**: The lock folder MUST belong to the user alone: other users may neither read nor write it. It is made when it is missing.
- **FR-004**: When the lock folder is a link, no folder, another user's or open to others, the lock MUST count as "could not be made"; nothing is written there, and no other folder is used instead.
- **FR-005**: A lock that a program from before this change holds in the asking program's temporary folder MUST count as taken, and a lock that the new program holds MUST keep such an older program out.
- **FR-006**: When no lock file can be made in the temporary folder because the folder is missing, may not be written to, or has a link in the place of the file, FR-005 has nothing to respect there, and the lock MUST be given all the same.
- **FR-007**: A lock that could not be taken in both places MUST leave neither of them held.
- **FR-008**: The holder MUST remove its lock files when it releases the lock, and the lock MUST be free as soon as its holder has ended in any way.
- **FR-009**: A program that waits for a lock MUST get it once the others let go, however often they took turns before; it never gives up with "taken". Only a lock that another program holds counts as "taken"; any other error of the system counts as "could not be made". Otherwise waiting, not waiting, and the difference between "taken" and "could not be made" MUST stay as they are for every place that uses the lock.
- **FR-010**: On Windows nothing MUST change: neither the lock nor any output.

### Out of scope, by name

- An older program with another `TMPDIR` than the new one is not seen by the new one, and the other way round. This was so between any two older programs; it ends when the last older program has ended.
- The locks of the Claude Code usage readings (MG-5236, MG-5242). They lie in the folder of the shared usage record, which is also a temporary folder, so two runs with different settings share neither the record nor its lock.
- Programs of different users, and programs on different computers: they don't exclude each other. On Linux two users could until now block each other by accident with one lock name; with a folder for each user this ends.
- What a program does when a lock can't be made stays with each program. Most refuse and say so. Three go on without the lock, as before and on Windows alike: the note of a decision beside a guarded file, the experiment runner's turn at the audio device, and the spending check of the test tool `real_validation`. FR-004 adds one more cause for this, the untrusted folder. The three belong to MG-5253 and MG-5239.
- The old place in a temporary folder that several users share, as `/tmp` is on Linux, has three weaknesses. All were there before, and all end when the old place is taken away:
  - Another user who guesses the name of a lock can make that file first and hold it. The program then takes the lock for "taken" and waits or refuses. It never writes without the lock because of this. Many Linux systems refuse to open such a file; then the program goes on, protected by the lock folder.
  - A link in the place of the old lock file is passed over (FR-006). An older program would follow it. So a user who plants a link can make an older and a new program of somebody else miss each other. Two new programs still meet in the lock folder.
  - Another user can make a folder with the name of the old lock file. Then the program reports "could not be made" and refuses each time, until that folder is gone. It never writes without the lock because of this, except in the three places named above.
- A program in a container or with a private `/tmp` of its own doesn't see the locks outside it.
- Taking the old place away again. It can go once no older program is in use; until then it costs one more small file per lock.

### Key Entities

- **Named lock**: a name that stands for one shared thing, such as a log; one program at a time holds it.
- **Lock folder**: the one folder per user in which the named locks lie.
- **Old place**: the temporary folder of the program, where the lock lay before.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100 of 100 tries with two different temporary folders, a second program is kept out while the first one holds the lock.
- **SC-002**: With five programs at once that add 40 entries each to one shared count under the lock, each with its own temporary folder, the count is exactly 200.
- **SC-003**: A lock of the old kind in the temporary folder keeps a new program out in 20 of 20 tries, and a new program keeps the old kind out in 20 of 20.
- **SC-004**: After the release of a lock, 0 lock files of its name are left in the two places.
- **SC-005**: The comparison with `main` shows 0 changed source files of the Windows platform part, and the Windows gate has 0 red tests.
- **SC-006**: With the planted fault that puts the lock back in the temporary folder only, the test of User Story 1 is red.
- **SC-007**: The test of this feature is green in 100 of 100 repeats.

## Assumptions

- The planted fault of SC-006 is written as a patch and is not run here. Every planted fault needs the owner's own yes.
- The Linux part is built and tested by linux-ci; on the Mac only the shared part of it can run, on folders that the test makes itself.
- The system keeps its promises: a file lock ends with its holder, the folder that macOS names for the user belongs to that user, and in `/tmp` only the owner can remove or rename an entry.
- `/tmp` exists on Linux, lies on the computer itself and can be written to. Where that is not so, the lock can't be made.
- MG-5245 changes other functions of the same platform part at the same time; the two don't depend on each other. MG-5253, MG-5239 and MG-5254 can come before or after this feature.
- The names of the locks stay as they are, so that the old and the new program mean the same lock.
- No network, no key and no Claude Code are used in any test.
