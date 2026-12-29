# Feature Specification: A failed record from a cell removes only its own files

**Feature Branch**: `feat/mg-4757-4760-record-safety`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MG-4758: when `factory record from-cell` fails, it removes only the files that this call created itself and are still as it wrote them; the folder goes only if this call made it and it is empty; a record that appears first is refused and left untouched." Source: finding 5 of the research sweep of 2026-12-25, confirmed by the lead in the code. MG-4747 has the same rule for the song import and hands this command over to this feature.

## Clarifications

### Session 2026-12-25

Autonomous run: reversible defaults recorded by the build agent, not owner approvals.

- Q: Who owns this command's clean-up, MG-4747 or MG-4758? → A: MG-4758 (lead, 2026-12-25). MG-4747 keeps the song import; its clean-up can't be used by this command.
- Q: What if an own file was changed by somebody after it was written? → A: It stays and is named (FR-004, FR-007). A name alone doesn't prove that the content is ours.
- Q: What if another program already added an event to the unfinished record? → A: Everything stays (FR-005). An event without its header would be worthless.
- Q: Is a foreign file that is already there when the command starts treated differently? → A: No change: a folder that holds files is refused before anything is written.
- Q: What if our own entry fails and its unfinished line can't be removed? → A: Everything stays, and the message says that it is this program's own unfinished entry (FR-007). It blames no other program.
- Q: What if a foreign event log, also an empty one, appears before our first entry? → A: Refused with `factory.record_exists`, naming it, and nothing is removed (FR-003, FR-005): that log may need the header.

## User Scenarios & Testing *(mandatory)*

`factory record from-cell` turns one reply of a factory run into a song record in a new or empty folder. It looks once whether the folder is empty. If anything fails after that, it deletes everything in the
folder. When another program has made a record there in the meantime, that record is deleted.

### User Story 1 - Another record appears first (Priority: P1)

Two runs of the command name the same empty folder. The second one finds that a record is there now. It says so and stops. The record of the first is untouched.

**Why this priority**: today the finished record of another program is lost.

**Independent Test**: put a foreign record into the folder between the look and the first write.

**Acceptance Scenarios**:

1. **Given** an empty or missing song folder, **When** another program's `record.json` appears before this call writes its own, **Then** the command is refused with `factory.record_exists` and every file in the folder is byte for byte as the other program left it.

---

### User Story 2 - A later failure removes only what this call wrote (Priority: P1)

The disk fills up after the first files were written. The files of this call are removed, so that the command can be started again. A file that somebody else put into the folder stays.

**Why this priority**: the clean-up is needed, but it must not touch the work of others.

**Independent Test**: let a foreign file appear after the header was written and make a later step fail.

**Acceptance Scenarios**:

1. **Given** a folder that this call made, **When** a later step fails and nothing foreign is there, **Then** the files and the folder are gone and the command works when it is started again.
2. **Given** a folder that was there before and empty, **When** a later step fails, **Then** the files are gone and the folder stays.
3. **Given** a foreign file in the folder, **When** a later step fails, **Then** that file and the folder stay and the files of this call are gone.
4. **Given** a foreign file with the name of a file that this call wants to write, **When** the call gets to it, **Then** the foreign file is not replaced and the command is refused.
5. **Given** another program added an event to the new record in the meantime, **When** a later step fails, **Then** nothing is removed and the message says so.

### Edge Cases

- A file of this call was changed by somebody after it was written: it stays, and the message names it.
- A file of this call can't be removed: the message names it.
- The parent folders that the command made stay, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before its own header is in place, the command MUST remove no file.
- **FR-002**: When a header of another program is there, the command MUST refuse with `factory.record_exists` and leave the folder's files untouched.
- **FR-003**: The command MUST NOT replace a file that it did not write; a taken name is refused with `factory.record_exists`, naming the file.
- **FR-004**: After a failure the command MUST remove the files that it wrote and that still have the bytes it wrote, and no others.
- **FR-005**: When the event log holds anything that this call did not write, the command MUST remove nothing. That covers an event of another program, a foreign log before our first entry, and an own unfinished line that could not be removed.
- **FR-006**: The command MUST remove the song folder only when it made that folder itself and the folder is empty.
- **FR-007**: The error MUST keep the code and message of the failure, and add which files of the call are left, if any, or that nothing was removed and why. The reason MUST be the true one: another program added to the record, another program is writing it, or this program's own unfinished entry is still there.
- **FR-008**: A record that is made without a failure MUST have the same files and bytes as before this feature.

### Key Entities

- **Own file**: a file that this call created and whose bytes it knows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested failure, 0 foreign files are changed or removed.
- **SC-002**: After a failure without foreign files, 0 files of the call are left and the same command then succeeds.
- **SC-003**: The existing tests of the command pass unchanged.

## Assumptions

- The cell's own files in the run folder are only read, as today; the record can always be made again.
- MG-4757 (header placed only when the name is free, lock around an entry) is in the same branch and comes first.
- A program that is killed in the middle can't clean up. A half-made record stays, and the same command is refused because the folder holds files. The person can remove that folder when `factory record check` shows no reply in it, or name another folder; the reply itself is still in the run folder.
- FR-003 has the limit of MG-4757: on a disk that can neither rename exclusively nor make a second name for a file, the file is made under its own name, only when that name is free; a program that ends in that instant leaves a part of it.
- No connection, provider or secret is involved.
