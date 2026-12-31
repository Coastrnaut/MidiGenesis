# Feature Specification: Strict restore refuses a damaged song; salvage restore lists what was lost and keeps the rest

**Feature Branch**: `feat/spec-ahead-2`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1641 (ledger AC-6, source CAP-0229, owner-start): "Strict restore refuses a damaged workspace, and salvage
restore lists the damaged versions and restores the intact ones." Test
`backlog.cap_0229.ac06_salvage_lists_damaged_versions`. Fail: strict restore opens a damaged workspace, or salvage
hides what was lost.

Already on main: strict restore (MG-349, restore as a new song from a backup) checks every file and decodes every
version, and refuses on any damage, leaving nothing behind (`test_workspace_restore`, `test_fault_corruption`). A
damaged song can still show an older readable version (MG-2112). Missing: a salvage restore that builds a new song from
the versions that still read, and a list of the versions that could not be saved.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: What makes a version "intact"? → A: Its stored content reads and decodes and its recorded content hashes match
  (the full content check the restore already uses); any failure makes it lost, with the error code as the damage code.
- Q: Who is the author of the kept versions? → A: The person (salvage is the person's action); each kept version's
  reason reads "Salvaged version #N" and keeps the source version id, so nothing claims to be the original record.
- Q: Is the salvage report stored with the new song? → A: Yes, as one event in the new song's history (kind
  `workspace.salvaged`: ids, numbers, codes and branch names; no music, no path), written in the same step as the song is published; it is also returned.
- Q: Is there a command-line form? → A: Not in this feature; the library call is used by the acceptance check and by the
  studio (an MG id of its own).

### Session 2026-12-31 (research's sentences, QUO; the causes were read again in d037eb5dcb..e8aa9281c6 and are there)

- Q: How can a version be stored that changes notes and locks at once? → A: As a stored copy: the lock rule, the rule for
  notes written by an AI and the rule for private marks ask about a new change, and this is none. Only salvage can do it;
  every other door keeps those rules (FR-003, FR-008). It is recorded as kind restore, with the reason named above.
- Q: What counts as saved? → A: Only what is in the new song. A version equal to the kept version before it is listed as
  same as before (FR-003, FR-004).
- Q: What if a version's own row is gone, not only its content? (outside converge, finding 1) → A: It is a lost version too. The report
  names what the song still says about it: its number, branch and time from its record in the history, or only that a later version or a branch
  names it. A number that is free without a recorded cleanup shows that a version was there. What can't be known stays empty and is never
  guessed. The versions before it are kept, although no branch leads to them any more (FR-003, FR-005).
- Q: Which mentions of a version count? → A: Its row, its record in the history, the version made from it, a merge, a branch, a name, a
  checkpoint, a task, a candidate, a decision, a promotion and the start of a branch (FR-005).
- Q: What can't be found this way? → A: The newest versions, when their rows, their records and every mention of them are gone. When a version
  without a number is missing at the end, the report says that more may be missing than are listed. When nothing at all is left of them, nothing
  in the file shows that they were there, and the report can't say so either.
- Q: May one damaged row, record or list stop the salvage? → A: No. It costs only what it alone would tell; the versions that can be read are
  saved, and the report says that some records can't be read and the list may be incomplete (FR-009). Only when the versions or the branches
  can't be listed at all is there no salvage.
- Q: What if a number is damaged? → A: When the row and the record in the history differ, the smaller one above the number of the version it was
  made from counts. A gap in the numbers that is far larger than the song (its known versions and 16 more) is a damaged number and no proof of lost
  versions; the report then says that more may be missing.
- Q: What if the record of a cleanup can't be read? → A: Versions that only the history or a free number shows aren't called lost then,
  because the person may have removed them; the report says that more may be missing (FR-009).
- Q: Does the new song keep who made a version and when? → A: No. Every saved version is the person's, with the time of the salvage; the
  window says so (MG-5385). Its reason names the source version, and the damaged song keeps the rest.
- Q: Can the event be too long? → A: Yes, after somewhat more than a hundred lost versions. The report then stands in several events of the same
  kind, stored in one step, and is read back as one (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Strict restore still refuses damage (Priority: P1)

A musician restores a song whose stored data is damaged. Strict restore, the default, refuses with a plain message
and creates nothing, so damaged music never appears as if it were whole.

**Why this priority**: half of the acceptance; it must stay the default.

**Independent Test**: damage one stored version of a song, run strict restore on it: refused, no folder created.

**Acceptance Scenarios**:

1. **Given** a song with one damaged version, **When** strict restore runs, **Then** it is refused, names the damage
   kind, and no target folder exists afterwards.
2. **Given** an undamaged song, **When** strict restore runs, **Then** it succeeds exactly as today.

---

### User Story 2 - Salvage restore keeps every intact version and lists the lost ones (Priority: P1)

The musician chooses salvage restore on the damaged song. A new song is created holding every version that still
reads, in the same order on the same branches, and a list names each damaged version (number, branch, when it was made,
what was wrong). Nothing is hidden: saved, same as before and lost versions together are the source's count.

**Why this priority**: the other half of the acceptance; "salvage hides what was lost" is the named failure.

**Independent Test**: a song with 6 versions on main and 2 on an alternative, two of them damaged: salvage gives a new
song with 6 readable versions whose music equals the source's, and lists the 2 damaged ones.

**Acceptance Scenarios**:

1. **Given** versions 1-6 on main with version 4 damaged, **When** salvage runs, **Then** the new song's main holds
   versions 1, 2, 3, 5, 6 with identical music, in that order, and the list names version 4.
2. **Given** an alternative branch forked at the damaged version 4, **When** salvage runs, **Then** the alternative is
   kept, forked from version 3 (the nearest intact one), and the report says so.
3. **Given** a salvage, **When** the report is read, **Then** saved + same as before + lost equals the number of source versions, and the
   report names the parts that are not carried (sessions, proposals, named versions, checkpoints).
4. **Given** the source song, **When** salvage has run, **Then** the source is unchanged (it was only read).

### Edge Cases

- Every version damaged: salvage refuses (nothing to keep) and creates nothing.
- The database cannot be opened at all: salvage refuses with the open error; nothing is created.
- The target folder exists: refused, as for strict restore; the existing folder is never written.
- A version whose row is gone: listed as lost with what the song still says about it; the versions before and after it are kept. Two
  neighbours gone with their records: both are counted, and a number that isn't certain is left out. A version that a recorded cleanup removed isn't lost.
- A version whose row is there but can't be read: listed as lost with its number and code; loading the rest goes on.
- One event, one version id, one list of the song or a parent's name is damaged: everything else is saved, and the report says that records can't be read.
- A very large damaged number, or a damaged record of a cleanup: no version is called lost for that alone.
- A damaged version that is a branch head: the branch is kept up to its last intact version; the report marks the head
  as lost.
- A merge version: kept with its first parent only when intact; the report says its other parents were dropped.
- Locks and region locks in kept versions are carried with the music (they are part of each version), also when the
  version that set or cleared them is lost.
- The target lies inside the source's folder, also by a relative path or through a link: refused, as for strict restore. Each existing parent folder of
  the target is also compared by its identity, so the same folder named through a network share of this computer is refused too.
- Song kinds: workspace songs only; a classic `.mgproj` file has its own text recovery.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Strict restore MUST stay the default and MUST keep refusing any damaged song with nothing created.
- **FR-002**: Salvage restore MUST be a separate, explicitly chosen action that reads the source only.
- **FR-003**: Salvage MUST create a new song folder holding every source version that reads intact, with identical
  music, on the same branches in the same order. A kept version is stored with the music, locks, plan and constraints it had,
  whatever changed between it and the kept version before it. A change that sets or clears locks and also changes notes
  (because a version between them is lost, or because the original was a restore, undo or redo) MUST be stored and MUST NOT
  stop the salvage. If one version still cannot be stored, it is listed as lost with that code and the others are kept (a
  failure of the storage itself stops the salvage, and nothing is left). Two versions are the same only when notes, locks,
  plan and constraints are all equal. A readable version that equals the kept version before it gets no second copy; the
  report lists it as same as before (source number and the copy it equals). saved + same as before + lost = total.
- **FR-004**: A branch whose fork point is damaged MUST fork from the nearest intact version on its parent's line, and
  the report MUST say so. When no version on the parent line before the fork is intact, the branch starts from the new song's
  empty first version and the report says so. Saved counts only versions that are in the new song after the salvage; no
  branch is left out without a line in the report.
- **FR-005**: Salvage MUST report every damaged version (sequence number, branch, creation time, damage code), counts
  of saved and lost versions that add up to the source total, the parts it does not carry, and whether
  the source's recorded backup fingerprint no longer matched. A version whose row is gone MUST be in this list, with every field that the
  song no longer tells left empty, and MUST count in the source total. The stored event holds every field of the report, so the list
  can be read again after a restart. Branch names are part of it (ids, numbers, codes and branch names; no music, no path).
- **FR-009**: A row, a record or a list that can't be read MUST NOT stop the salvage while the versions and the branches can be listed. The report
  MUST say when something about the versions couldn't be read, and when more versions may be missing than it lists. It MUST NOT call a
  version lost that only a damaged number or an unreadable cleanup record points to.
- **FR-006**: Salvage MUST refuse, creating nothing, when no version is intact, the source cannot be opened, or the
  target exists.
- **FR-007**: The report MUST contain no file paths; neither action MAY make a network or provider call.
- **FR-008**: Each kept version MUST be stored through the song's normal versioned change path, so every kept version
  passes the same validation of its content as any edit. The rules that ask whether a person may make a change (locks,
  notes written by an AI, private marks) are not asked of a copy.

### Key Entities

- **Salvage report**: source workspace id, saved count, lost count, list of versions that are the same as before, list of lost versions (sequence, branch, time,
  code), list of re-forked branches, list of parts not carried, fingerprint-mismatch flag, whether something couldn't be read, whether more may be missing, the new song's id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Strict restore on the planted damaged song: refused, 0 folders created.
- **SC-002**: Salvage on the planted song: 6 saved, 0 same as before, 2 lost, total 8.
- **SC-003**: 6 of 6 saved versions have music equal to the source version (canonical hash equal).
- **SC-004**: The source database's bytes are unchanged after both actions.
- **SC-005**: Of a song in which one version's row is gone, with or without its record, every other version is saved, and the missing one is listed with exactly what the song still tells.
- **SC-006**: With one damaged event, version id, parent, number or missing list, all versions that can be read are saved, 0 are called lost for that alone, and the report says that records can't be read. The report read back after a restart is the same.
- **SC-007**: When the newest versions are gone with their records, each one that a name, a checkpoint or a branch still names is listed, and the report says that more may be missing.

## Assumptions

- The source is a song folder's database or a backup folder's database; for a backup folder salvage reads the database
  even when the backup's file fingerprint no longer matches (the mismatch is reported).
- Kept versions are new versions of a new song (new ids); each records the source version it came from in its reason.
- The studio's "Salvage restore" choice and the report view are MG-5385 (`window-salvage-restore`),
  allocated before this feature is recorded; until then no text says that a musician can salvage a song.
- Possible split (if over 3 hours): MG-1641 main branch only; MG-1641b other branches and re-forks.
