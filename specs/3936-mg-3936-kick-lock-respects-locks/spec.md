# Feature Specification: kick-lock refuses to change locked notes, tracks, sections and regions

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-3936 (lock and save audit of 2026-12-22, finding 4)

## Context

`midigenesis kick-lock` moves bass notes onto the kick drum. It never looks at locks: with a locked bass it moves the locked
notes, writes the file and reports success. MG-3558 promised that every command that writes a song checks all locks first. Its
list of commands does not have this one, and nothing notices when a command is missing from the list.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: When some notes that would move are locked and others are free, does the command move the free ones? → A: No, it refuses. A
  half-done lock to the kick would look finished; the message says what to unlock.
- Q: Which code stands in front of the refusal? → A: `locks.refused`, as in the other commands of MG-3558. This command had no code of
  its own for locks, so there is nothing to keep.
- Q: What counts as writing a song for the list of commands? → A: A function of the command line that saves a project, or that turns
  a song into a MIDI file. Reports, sound files and texts are not songs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Locked bass notes stay where they are (Priority: P1)

A person has locked the bass, or part of it, and runs kick-lock on the project. The command refuses, says what is locked, and
writes nothing.

**Why this priority**: a lock that one command ignores is no lock.

**Independent Test**: one project for each kind of lock, each with a bass note that the command would move.

**Acceptance Scenarios**:

1. **Given** a project whose bass track is locked, or one bass note, or a section, or a region, and a bass note in it that would move,
   **When** the person runs kick-lock, **Then** it ends with the code for "refused by a rule", the message names the lock, no output
   file exists, and the input file is unchanged.
2. **Given** the same locks, **When** only notes outside them would move, **Then** the file is written and the locked notes are
   identical to before.
3. **Given** a locked drum track and an unlocked bass, **When** the person runs kick-lock, **Then** it works as before, because the
   drums are only read.
4. **Given** a locked bass on which nothing would move, **When** the person runs kick-lock, **Then** it succeeds.

---

### User Story 2 - No command is forgotten again (Priority: P2)

A developer adds a command that writes a song. A test fails until the command checks the locks, or until a reviewed line says why
it does not need to.

**Why this priority**: this gap existed because the list was kept by hand.

**Independent Test**: take the check out of a command, take a line out of the list, add a line for a command that does not exist;
each makes the test fail.

**Acceptance Scenarios**:

1. **Given** the list of commands that write a song, **When** a command that writes one is not in it, **Then** the test fails and names
   the command and its file.
2. **Given** a command that is listed as checked, **When** its check is removed or comes after the first write, **Then** the test fails.

### Edge Cases

- A note outside a locked section would move into it: refused, because the locked bars would sound otherwise.
- The stored region locks cannot be read: refused when something would change, as by the other commands. A run
  that moves nothing succeeds.
- The input is an MGChart, which has no locks: as before.
- The output is a MIDI file or an MGChart, which keep no locks: the locks of the input are checked all the same.
- `--json`: a refusal prints no JSON; the reason goes to the error output, as for the other refusals of this command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: kick-lock MUST refuse a change to locked material (track, single note, chord, section, region) before it writes anything, with
  the exit code 5 and the refusal text of MG-3558.
- **FR-002**: A refused run MUST leave no output file and MUST NOT change the input file. An output file from an earlier run MUST stay
  as it was.
- **FR-003**: A run that changes nothing that is locked MUST succeed and keep the locked notes identical.
- **FR-004**: For songs without locks and for MGChart input, the output files, the text and the JSON MUST be the same bytes as before.
- **FR-005**: One reviewed list MUST name every function of the command line that writes a song: either as checked, or with the reason
  why it needs no check (a new song, an unchanged song, a helper whose callers are in the list, or nothing is kept). A test MUST fail when a writer is missing from the list, when a listed one does not
  exist, and when a checked one has no check before its first write.
- **FR-006**: The test that runs the other writing commands on locked songs MUST run kick-lock as well.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 kinds of lock that the command can reach (track, note, section, region; it moves notes, not chords) are refused with the lock named and 0 files written.
- **SC-002**: 4 of 4 of the same locks let a run through that moves only notes outside them, with 0 locked notes changed.
- **SC-003**: A song without locks and a chart give 0 different bytes compared with the program before the change.
- **SC-004**: Planted faults are caught: the check removed, and kick-lock taken out of the list.

## Assumptions

- kick-lock does not work around locks by moving only the free notes when a locked one would move. The person asked for a lock of
  the whole bass to the kick; half of it would be a silent difference. Unlocking, or a smaller window, is their choice.
- The list covers the command line. The studio and the MCP tools store through the song workspace, which has its own check (MG-3561,
  MG-3931).
- Command line only, so there is no classic and folder pair.
