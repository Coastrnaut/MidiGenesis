# Feature Specification: a stopped save's own temporary file is cleared at the next save (MG-4970)

**Feature Branch**: `feat/mg-4970-stale-own-temp-files` (from c4f3744e99)
**Created**: 2026-12-25
**Status**: Draft
**Input**: Lead 2026-12-25 (from the Mac's entry, docs/lab/macos.md at d83d00b380): a program killed inside its own save
leaves its hidden temporary file `.<file name>.<process id>-<n>.tmp` beside the file (seen in a clip folder: macOS, 27 of 192
copies under load). Clearing such files is MG-4970: only the program's own name pattern, and only of processes that no
longer run.

## Background

Every durable save writes the new bytes to a hidden temporary file next to the target, named
`.<target name>.<process id>-<counter>.tmp` (from this feature: `.<target name>.<computer mark>.<process id>-<counter>.tmp`), then moves it over the target. If the program is killed between the two, the
temporary file stays. The target itself is whole (old or new bytes), but a hidden file is left in the person's folder and
another program reading the folder (a DAW, a test that counts files) sees it.

## Clarifications

### Session 2026-12-25

- Q: When is a left temporary file cleared? → A: At the next save of the same target, before the new temporary file is
  written (reversible lead decision): no folder scan at program start, no clearing of other targets' files.
- Q: Which files may be removed? → A: Only names `.<that target's name>.<this computer's mark>.<digits>-<digits>.tmp` (mark: 2026-12-26) in the target's folder,
  plain files, whose process id is not running and is not this program's own; nothing else (reversible lead decision).
- Q: What if a process id is in use again by another program? → A: Then it counts as running and the file is left: a file
  is never removed on a guess. Likewise a process the program may not inspect (another user's) counts as running.

### Session 2026-12-26

- Q: A process id says nothing about another computer: in a network or synced folder, is another computer's live temporary
  file kept? → A: Yes (lead 2026-12-26). The temporary name gains this computer's mark,
  `.<target name>.<mark>.<pid>-<n>.tmp` (mark: 16 lowercase hex of a stable hash of the computer name). Only files with
  this computer's mark are cleared; names without a mark (older saves) or with another mark are kept; when the computer
  name is unknown nothing is cleared (reversible lead decision on the mark's form).

### Session 2026-12-28

- Q: Two computers can have the same name. Whose file is it then? → A: The mark is made of the computer's name and the id that the
  system gave its installation, so two computers of the same name have two marks. When one of the two can't be read, the
  computer can't be told and nothing is cleared (lead 2026-12-28: a file that may come from another computer is kept).
- Q: The process id in the name runs now, but another program has taken the number. → A: Kept, as in the answer of 2026-12-25;
  now with a test of its own (FR-005 b2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No hidden leftovers after a stopped save (Priority: P1)

A person's export or clip save was stopped (killed, crashed, power cut) inside its write. The next time the same file is
saved, the hidden leftover from the stopped save is gone and the folder holds only the person's files.

**Independent Test**: plant `.<name>.<this computer's mark>.<id of a finished process>-1.tmp` beside a target, save the target, check the planted
file is gone and the target holds the new bytes.

**Acceptance Scenarios**:

1. **Given** a leftover `.clip.mid.<mark>.<id>-3.tmp` (this computer's mark) whose process no longer runs, **When** `clip.mid` is saved, **Then** the
   leftover is removed and `clip.mid` holds the new bytes.
2. **Given** a temporary file of a process that still runs (another save in progress), **When** the same target is saved,
   **Then** that file is left untouched.
3. **Given** files that only look similar (`clip.mid.123-1.tmp` without the dot, `.clip.mid.abc-1.tmp`, `.other.mid.123-1.tmp`,
   a folder of that name), **When** `clip.mid` is saved, **Then** none of them is touched.
4. **Given** a leftover with another computer's mark (a network or synced folder) whose process id is not running here,
   **When** the same target is saved, **Then** it is left untouched.
5. **Given** a leftover that cannot be removed (read-only, held open), **When** the target is saved, **Then** the save
   still succeeds and the leftover stays.

### Edge Cases

- A leftover without a computer mark (written before this feature) or with another computer's mark is never removed.
- When this computer's name or the id of its installation cannot be read, no leftover is removed (the save itself is unchanged).
- This program's own process id in a name (an earlier save of this run that is still being written, or a counter clash)
  is never removed.
- A process id too large to be one is treated as not matching the pattern (left alone).
- The clearing never makes a save fail and never changes what a save reports.

## Requirements *(mandatory)*

- **FR-000**: A durable save MUST name its temporary file `.` + T's file name + `.` + this computer's mark + `.` + process id
  + `-` + counter + `.tmp`; the mark is 16 lowercase hex characters derived from the computer's name and the id of its
  installation, the same on every run of this computer and different on two computers of the same name.
- **FR-001**: Before writing its temporary file, a durable save of target T MUST look in T's folder for plain files named
  exactly `.` + T's file name + `.` + this computer's mark + `.` + one or more digits + `-` + one or more digits + `.tmp`.
  When the computer's name or the id of its installation cannot be read it MUST remove nothing.
- **FR-002**: It MUST remove such a file only when the process id in its name is not this program's and no process with
  that id is running.
- **FR-003**: It MUST never remove or change any other file or folder.
- **FR-004**: A removal that fails MUST be ignored; the save result is unchanged.
- **FR-005** (planted tests): (a) a planted leftover of a finished process is removed by the next save; plant: no clearing
  → red; (b) a leftover naming a running process (the test's own) is kept; plant: liveness not checked → red; (b2) a
  leftover with the id of another process that runs is kept until that process has ended; same plant → red; (c) the
  look-alike names of Story 1 scenario 3 are kept; plant: a looser name match → red; (c2) a leftover with another
  computer's mark and an id that is not running here is kept, and so is one without a mark; plant: mark not compared → red; (d) cli.group5_midi_export_e2e no
  longer needs its own clean-up of such files (its retry stays as a guard).

## Success Criteria *(mandatory)*

- **SC-001**: After a stopped save and one more save of the same file, 0 hidden temporary files of finished processes are
  left for that file.
- **SC-002**: 0 files of running processes or of other names are removed in every planted case.
- **SC-003**: Save time does not change measurably: one listing of the target's folder per save.

## Assumptions

- "Not running" is decided by a check that says so only when the system reports that no process has that id (the existing
  start-time reading also returns nothing for a process it may not read, so it cannot decide this; plan R1). On a system
  with no such check nothing is removed.
- Saves in very large folders pay one folder listing; a folder of 10,000 entries is assumed fine (to be measured in plan).
