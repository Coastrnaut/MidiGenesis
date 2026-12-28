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
- Q: A save is stopped after it wrote its temporary file and before that file takes the target's place. The newest bytes are then
  only there. May the next save remove it? → A: Not for 7 days (ruling 486). A file younger than 7 days is never removed, whatever
  its size, so that a person can still get the bytes back. A file dated in the future or without a readable age is kept too.
- Q: The mark makes the temporary name 17 characters longer. What happens to a save whose path or name only just fits? → A: It must
  not fail for that (ruling 486). When the long name can't be created, the save uses the name without the mark, as before this
  feature. If that save is stopped, its file is never removed, because nothing says whose it is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No hidden leftovers after a stopped save (Priority: P1)

A person's export or clip save was stopped (killed, crashed, power cut) inside its write. The next time the same file is
saved a week or more later, the hidden leftover from the stopped save is gone and the folder holds only the person's files. Until
then it stays, because it can hold the newest bytes.

**Independent Test**: plant `.<name>.<this computer's mark>.<id of a finished process>-1.tmp`, 8 days old, beside a target, save the target, check the planted
file is gone and the target holds the new bytes.

**Acceptance Scenarios**:

1. **Given** a leftover `.clip.mid.<mark>.<id>-3.tmp` (this computer's mark), 8 days old, whose process no longer runs, **When** `clip.mid` is saved, **Then** the
   leftover is removed and `clip.mid` holds the new bytes.
2. **Given** a temporary file of a process that still runs (another save in progress), **When** the same target is saved,
   **Then** that file is left untouched.
3. **Given** files that only look similar (`clip.mid.<mark>.123-1.tmp` without the dot, `.clip.mid.<mark>.abc-1.tmp`,
   `.other.mid.<mark>.123-1.tmp`, a folder or a link of the pattern's name), **When** `clip.mid` is saved, **Then** none of them is touched.
4. **Given** a leftover with another computer's mark (a network or synced folder) whose process id is not running here,
   **When** the same target is saved, **Then** it is left untouched.
5. **Given** a leftover that cannot be removed (read-only, held open), **When** the target is saved, **Then** the save
   still succeeds and the leftover stays.
6. **Given** a leftover of this computer whose process no longer runs and which is younger than 7 days, **When** the same target is
   saved, **Then** it is left untouched with every byte.
7. **Given** a target whose path only just fits, **When** it is saved, **Then** the save succeeds as before this feature.

### Edge Cases

- A leftover without a computer mark (written before this feature) or with another computer's mark is never removed.
- When this computer's name or the id of its installation cannot be read, no leftover is removed (the save itself is unchanged).
- This program's own process id in a name (an earlier save of this run that is still being written, or a counter clash)
  is never removed.
- A process id too large to be one is treated as not matching the pattern (left alone).
- A save stopped between writing and replacing leaves a whole temporary file with the newest bytes, while the target is older or
  missing. It is kept for 7 days. The recovery journal and the stored versions cover most of this case.
- A copied disk image, a container or a sandbox can have this computer's name and installation id but process ids of its own. If two
  of them write the same target in one folder, only a file 7 days old can be taken for a stopped one.
- The age of a leftover is its last-write time against this computer's clock. A clock that is 7 days or more ahead at the later save, or was
  that far behind when the save was stopped and was put right since, makes a young file look old, and it is removed. The same holds for a
  network drive whose server's clock is that far behind. Such a file still has this computer's mark and the id of an ended process.
- A file in the folder whose name has no UTF-8 form (on Windows half a character pair, as after a program cut a long name inside an emoji) is
  left alone, and the clearing goes on.
- The target itself, one of its folders, or the file that keeps a folder from its new name has such a damaged name: the save or the renaming
  works or fails as with any other name, and a message shows the damaged part as U+FFFD (ruling 492).
- The clearing never makes a save fail and never changes what a save reports.

## Requirements *(mandatory)*

- **FR-000**: A durable save MUST name its temporary file `.` + T's file name + `.` + this computer's mark + `.` + process id
  + `-` + counter + `.tmp`; the mark is 16 lowercase hex characters derived from the computer's name and the id of its
  installation, the same on every run of this computer and different on two computers of the same name.
- **FR-001**: Before writing its temporary file, a durable save of target T MUST look in T's folder for plain files (never
  folders, and never links) named
  exactly `.` + T's file name + `.` + this computer's mark + `.` + one or more digits + `-` + one or more digits + `.tmp`.
  When the computer's name or the id of its installation cannot be read it MUST remove nothing.
- **FR-002**: It MUST remove such a file only when the process id in its name is not this program's, no process with
  that id is running, and the file was last written 7 days ago or earlier.
- **FR-003**: It MUST never remove or change any other file, folder or link.
- **FR-004**: A removal that fails MUST be ignored; the save result is unchanged.
- **FR-005** (planted tests): (a) a leftover of a finished process, 8 days old, is removed by the next save; plant: no clearing
  → red; (b) a leftover naming a running process (the test's own) is kept; plant: liveness not checked → red; (b2) a
  leftover with the id of another process that runs is kept until that process has ended; same plant → red; (c) the
  look-alike names of Story 1 scenario 3 are kept; plant: a looser name match → red; (c2) a leftover with another
  computer's mark and an id that is not running here is kept, and so is one without a mark; plant: mark not compared → red; (d) cli.group5_midi_export_e2e
  removes no such file by hand: an attempt that was killed inside its own write leaves it, and the next attempt has a folder of its
  own; (d2) a save beside a file with a damaged name succeeds, that file stays and an old leftover still goes; no plant, its red run is on the code before its own repair (T013); (e) a leftover younger than 7 days (just written, 6 days and 23 hours old, dated tomorrow) is kept with every byte; plant: the
  age not looked at → red; (f) a save whose name or path only fits without the mark succeeds; plant: no second name → red.
- **FR-006**: When the temporary file can't be created under the name of FR-000, the save MUST try the name without the mark once. So
  the longer name never makes a save fail that worked before.
- **FR-007**: A durable save and the renaming of a finished folder MUST NOT throw because a name has no UTF-8 form. Their messages MUST show such
  a name with U+FFFD in place of the damaged part (ruling 492).

## Success Criteria *(mandatory)*

- **SC-001**: After a stopped save and one more save of the same file a week later, 0 hidden temporary files of finished processes are
  left for that file.
- **SC-002**: 0 files of running processes, of other names or younger than 7 days are removed in every planted case.
- **SC-003**: One save costs one listing of the target's folder: less than 1 ms more beside 1,000 files and less than 5 ms more beside
  10,000 files on the owner's PC (median of 101 saves).
- **SC-004**: 0 saves fail because of the longer temporary name.

## Assumptions

- "Not running" is decided by a check that says so only when the system reports that no process has that id (the existing
  start-time reading also returns nothing for a process it may not read, so it cannot decide this; plan R1). On a system
  with no such check nothing is removed.
- Saves in very large folders pay one folder listing; measured on 2026-12-28 (Windows, the folder on
  the built-in drive, two runs): a save took 2.8 to 3.5 ms alone, 3.5 to 3.8 ms beside 1,000 files and 6.3 to 6.5 ms beside 10,000.
  A network folder can be slower; it was not measured.
