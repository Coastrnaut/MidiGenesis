# Feature Specification: The plan and the project of a change are saved together

**Feature Branch**: `platform/macos-arm64` (joins in gate 13)

**Created**: 2026-12-28

**Status**: Draft

**Input**: User description: "MG-5271 (row 161): `src/cli/mgl_cli.cpp:909-910` writes `--out-plan` before `--out-project`, so a failed project write leaves a new plan beside an old project. What must hold: either both files are new, or both are as before, and the message says which; think of the kill between the two as well. Red first." (lead, docs/lab/macos.md, 2026-12-28 12:23 EST)

## Background

A song can lie in two files: the **plan** (the text that says how the song is built) and the **project** (the notes). `mgl patch`
and `mgl fill` read both, change the song and save both. People often name the same two files for reading and for saving.

Today the plan is saved first and the project second. If the second save fails (disk full, folder without write access, the
file is open in another program on Windows), or if the program is stopped in between, a new plan stands beside an old project.
The message names only the project. A second try is refused, because the change was made for the old plan: the two files don't
belong together any more, and nothing says how to get them back.

`mgl fill` has the same two lines as `mgl patch`, so both are meant here.

## Clarifications

### Session 2026-12-28

Answered by the author with the recommended, reversible default (autonomous run).

- Q: Two files can't be replaced in one step. What holds after a stop between them? → A: The change is kept in full in a note beside the project before the first file is replaced. The next `mgl patch`, `mgl fill` or `mgl revision` that is given the same two files finishes it, so both are new.
- Q: Forward or back after a stop? → A: Forward when the plan is already new and the project still is what it was. In every other case the files are left as they are.
- Q: And after a failed save, where the program still runs? → A: Back. The plan gets its old content again, or is removed if there was none.
- Q: May a command that promises to write nothing (`--dry-run`, `mgl revision`) finish the save? → A: No. It works with the finished state, says so, and writes nothing.
- Q: What if somebody changed one of the two files after the stop? → A: Their file is never overwritten. The finished project of the stopped save is kept under a name of its own, and the command says so and that the two files may not belong together any more. (Changed after the outside reading: before, it was dropped.)

### Session 2026-12-28, after the outside reading of `dbbe452e71`

- Q: And when nobody can tell, because a file can't be read just now? → A: Every one of these commands stops with a file error and changes nothing.
- Q: From when to when does a command keep other programs away from the project? → A: From before it reads the two files until it has saved.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed save changes nothing (Priority: P1)

A person changes a song in place. The project can't be saved. Both files are as before, the message says so, and after the
cause is gone the same command works.

**Why this priority**: today it splits the pair, and the person can't go on.

**Independent Test**: make the project impossible to replace and run `mgl patch` and `mgl fill`.

**Acceptance Scenarios**:

1. **Given** a plan and a project that belong together, **When** `mgl patch` can't save the project, **Then** both files hold what they held, the program ends with the code for a file error, and the message names the file that failed and says that both files are as before.
2. **Given** the same, **When** `mgl fill` can't save the project, **Then** the same holds.
3. **Given** no file at the place for the new plan, **When** the project can't be saved, **Then** no plan is left there either.
4. **Given** scenario 1, **When** the cause is gone and the same command runs again, **Then** it works.
5. **Given** the plan can't be saved, **When** `mgl patch` runs, **Then** both files are as before and the message says so.

---

### User Story 2 - A stop between the two files is made good (Priority: P1)

The program is stopped (power cut, closed window, end of the process) after the plan was replaced and before the project was.

**Why this priority**: it can't be prevented, and without help the pair stays split.

**Independent Test**: stop the program at each step of saving, then ask for the revision of the pair.

**Acceptance Scenarios**:

1. **Given** a stop at any moment of the save, **When** the person runs `mgl revision` with the two files, **Then** it gives the revision of the song before the change or after it, never one of a split pair.
2. **Given** a stop after the plan was replaced, **When** `mgl patch` or `mgl fill` is run with the two files, **Then** the project is finished first, the command says so, and then does its own work on the finished pair.
3. **Given** the same stop, **When** `mgl revision` or a dry run is run, **Then** it works with the finished state, says so, and changes no file.
4. **Given** the same stop and a project that somebody changed afterwards, **When** any of these commands is run, **Then** that project isn't overwritten, the command says that the two files may not belong together any more, and one that writes keeps the project of the stopped save under a name of its own.
5. **Given** a stop before the plan was replaced, or after both were, **When** the next change is saved, **Then** nothing of the earlier save is left lying around but the program's own temporary file, as with every save today.
6. **Given** the same stop and a file that can't be read just now, **When** any of these commands is run, **Then** it ends with the code for a file error and changes nothing.

---

### User Story 3 - The normal case stays as it is (Priority: P2)

A person changes a song and nothing fails. They notice nothing of this feature.

**Why this priority**: it is the usual case, but it works today; it only must not get worse.

**Independent Test**: the existing tests of both commands, unchanged.

**Acceptance Scenarios**:

1. **Given** nothing fails, **When** `mgl patch` or `mgl fill` saves, **Then** both files, the answer and the exit code are byte for byte what they were, and no further file stays behind.

### Edge Cases

- The plan and the project are the same file: refused, and nothing is left behind. Today the project silently replaces the plan. The same for two names that differ only in capitals, where the disk takes them for one.
- The plan and the project lie in different folders, and the song's folder is moved or renamed after a stop.
- Two commands save the same project at the same time: one waits for the other before it reads. If that takes too long, it changes nothing and says so.
- The old plan can't be put back after a failed project save: the message says which file is new and which is old, and the note stays, so that the next command finishes the pair.
- The disk takes the new file but doesn't confirm it: both files are new, and the message says that this wasn't confirmed.
- The change leaves the plan as it is (`mgl fill` always does): after a stop, the project alone can be missing; it is finished in the same way.
- A damaged note: it is named, never followed, and replaced by the next save.
- Another program (a virus scanner, a sync program) holds one of the files longer than the program waits: the code for a file error, nothing changed.
- The plan is to be saved under the name of the project's backup or of the note: refused like one file for both.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After `mgl patch` or `mgl fill` has ended by itself, both files MUST be new or both MUST be as before, unless putting back the plan failed as well.
- **FR-002**: Every message about a failed save MUST say what the two files hold now: both as before, both new, or which is new and which is old.
- **FR-003**: Before the first of the two files is replaced, everything needed to finish the change MUST be stored beside the project.
- **FR-004**: `mgl patch` and `mgl fill` that are given the two files of an unfinished save MUST finish it before they read them, and say so. When it can't be told whether an earlier save was finished, because the note or one of the two files can't be read, the command MUST end with the code for a file error and change nothing.
- **FR-005**: `mgl revision` and the dry runs MUST work with the finished state of an unfinished save, say so, and write nothing. When it can't be told, the last sentence of FR-004 holds for them, too.
- **FR-006**: A file that is neither what it was before the save nor what the save wanted MUST NOT be overwritten by finishing it. The project of the stopped save MUST be kept then, and the message MUST say that the two files may not belong together any more.
- **FR-007**: An unfinished save MUST only be applied when the command names the same plan and the same project. A save to that project finishes it first in any case.
- **FR-008**: Two programs that change the same project in its place MUST NOT mix their steps, reading included.
- **FR-009**: Without a failure, both files, the answer, the exit code and the folder's content MUST be as before this change.
- **FR-010**: The same file for plan and project, or the project's backup or the note as the plan, MUST be refused as a usage error, with nothing left behind.

### Key Entities

- **Unfinished save**: a file `.<project>.unfinished-save` beside the project, there only while the two files are being replaced: which plan, what both files were and what the plan becomes (as fingerprints), and the full new project.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the unchanged program a failed project save leaves a split pair in 2 of 2 commands; afterwards in none.
- **SC-002**: The program is stopped at every step of the save: afterwards the pair is whole in every case. On the unchanged program, stopping it as soon as the plan is new leaves a split pair.
- **SC-003**: In every failure of the tests, what the message says about the two files is what they hold.
- **SC-004**: The existing tests of `mgl patch`, `mgl fill` and `mgl revision` pass unchanged.

## Assumptions

- A stop is the end of the process or of the computer. A damaged disk is not meant.
- The song's plan and project already lie readable on the disk; that file adds nothing that isn't in them. No network, no key, no provider.

## Limits

- Only the three commands above look for an unfinished save. A person who opens the project in the studio after a stop sees the old song, whole and readable. If they save it there, the next `mgl patch` or `mgl fill` keeps the project of the stopped save under a name of its own and says so (MG-5299 is for the studio).
- `mgl revision` or a dry run during another program's save can meet the note just as it goes. It then ends with the code for a file error and says to try again.
- `mgl compile` with `--project` and the other commands that write more than one file aren't changed here (MG-5298).
- Two commands that change the same song one after the other, where the second one's result goes to other files or replaces the first one's: as before, nobody is asked.
- A reading command takes no lock. In the moment between its look for an unfinished save and its reading, a save by another program can begin.
- Two computers on one network or sync folder aren't kept apart: the lock holds on one computer. A sync program can bring the files over in any order; the note is followed only when everything fits.
- The note's name is longer than the project's. A project whose name or path is almost as long as the system allows can't be saved by these commands any more; both files stay as before.
