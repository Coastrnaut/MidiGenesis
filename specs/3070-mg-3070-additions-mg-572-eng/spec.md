# Feature Specification: The restore procedure runs end to end (additions to MG-572)

**Feature Branch**: `feat/r7-g027-song` (no own branch; spec folder `specs/3070-mg-3070-additions-mg-572-eng`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3070, a rule-8 addition to the passed MG-572 (Workspace format guide), source research_a R-IDEA-6355.
AC-1: the restore procedure in the workspace format guide (health, keep the damaged folder, rescue export, restore as a
new workspace, validate and history, library resolve) is never run end to end; only its restore and verify steps are
tested. Add one automated run of the whole procedure on real workspace files through the workspace command line,
offline, that fails when any step's documented outcome does not hold.

## Clarifications

### Session 2026-12-22

- Q: What damage does the run apply to the song folder? → A: The 4 KiB block starting at byte 8192 of the song's
  database file is overwritten with the byte 0x5A, the same damage the health tests use; the file still opens, so the check reports problems instead of an
  unreadable file.
- Q: Which outcome of the rescue export must the run require? → A: Either documented outcome is accepted (a readable copy
  whose content equals a stored version, or a refusal with no output file), because the damage decides which versions
  still read; the run reports which one happened.
- Q: What must the library show when the original and the restored copy share one identity? → A: The library entry is
  made for the original before the damage; resolve over both folders must list the restored copy and must not change
  any folder; it may keep the remembered location or report both, but it never deletes or rewrites a copy.
- Q: Where do the backup, the rescue copy, the restored folder and the library file live? → A: All in one temporary
  folder of the run; nothing outside it is read or written except the guide text, which is only read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A damaged song is rescued by following the written procedure (Priority: P1)

A musician's song folder is damaged. They follow the restore procedure from top to bottom: they check the song, leave
the damaged folder alone, copy out what still reads, restore a backup into a new folder, check the new folder, and use
the song library to choose between the two copies of the song. Every step does what the procedure says, and at the end
they have a working copy of their song and an untouched damaged folder.

**Why this priority**: the procedure is the last line of defence against losing a song; a step that silently does
something else would only be discovered when someone needs it.

**Independent Test**: one automated run, `workspace.rescue_procedure`.

**Acceptance Scenarios**:

1. **Given** a song with several versions, a backup of it, and a later damage to its folder, **When** the check step
   runs, **Then** it reports the stored data as damaged with the documented exit status and changes nothing.
2. **Given** the damaged folder, **When** every later step runs, **Then** every file in the damaged folder has exactly
   the bytes it had before the procedure started.
3. **Given** the damaged folder, **When** the rescue export step runs, **Then** it either writes a readable copy of a
   version or refuses with nothing written; it never writes a partial file and never writes into the damaged folder.
4. **Given** the backup, **When** it is restored into a new folder, **Then** a new workspace is created there; **and
   given** an altered copy of the backup, **then** the restore is refused and the target folder is not created.
5. **Given** the new workspace, **When** it is validated and its history listed, **Then** validation reports no problems
   and the history lists the versions the backup held, with the newest version's content equal to the backed-up one.
6. **Given** the song library knows the original song and the restored copy shares its identity, **When** the person
   asks the library to resolve the song over both folders, **Then** the restored copy is listed and no folder changes;
   **When** the person forgets the library entry, **Then** the entry is gone and no song folder changes.

### Edge Cases

- A damaged folder that cannot be opened at all is still reported damaged by the check step (already covered by MG-335;
  the run overwrites one 4 KiB block so the file still opens and later steps have something to read).
- The run never repairs anything in place; any write into the damaged folder fails the run.
- Physical disk faults and studio-only menu entries are out of scope; the studio steps are covered by their own tests.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One automated run MUST perform the procedure's steps in the documented order on real workspace files:
  check, keep the folder, rescue export, restore as a new workspace, validate and history, library resolve and forget.
- **FR-002**: The check step MUST report the damaged song as damaged with the documented exit status (5) and MUST NOT
  change any file.
- **FR-003**: Every file of the damaged folder MUST keep its exact bytes from the start of the procedure to its end.
- **FR-004**: The rescue export MUST end in one of two outcomes: a readable copy whose content equals a stored version,
  or a refusal with no output file; it MUST NOT write into the damaged folder.
- **FR-005**: Restoring the backup MUST create a new workspace in a new folder; restoring an altered backup MUST be
  refused and MUST NOT create the target folder.
- **FR-006**: The restored workspace MUST validate with no problems, and its history MUST list every version the backup
  held, with the newest content equal to the backed-up content.
- **FR-007**: Resolving the song in the library over the original and restored folders MUST list the restored copy (as
  the resolved location or as a candidate) and MUST change no folder; forgetting the entry MUST remove it and MUST change no song folder.
- **FR-008**: The run MUST check that the procedure text still names each command it runs, so the guide and the run
  cannot drift apart unnoticed.
- **FR-009**: The run MUST be offline, with no provider, and MUST change no product behaviour, schema or golden.

### Key Entities

- **Original song folder**: the workspace the person worked in; damaged during the run.
- **Backup**: a verified copy made before the damage, from which the restore starts.
- **Rescue copy**: the optional exported copy of a version that still reads.
- **Restored workspace**: the new folder made by the restore; it keeps the backup's workspace identity.
- **Song library entry**: the library's record of the song, used to choose between copies.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 procedure steps run in one pass, and each step's documented outcome is checked.
- **SC-002**: 0 bytes change in the damaged folder across the whole run.
- **SC-003**: The restored song lists 100% of the backed-up versions and validates with 0 problems.
- **SC-004**: A planted fault in any one step makes the run fail: a write into the damaged folder (keep), a partial
  rescue file left behind (rescue export), a restore that accepts an altered backup (restore), a missing version in the
  restored history (validate and history), a library resolve that does not list the restored copy (library), or a
  procedure text that no longer names a command (guide). The check step uses fixed damage and needs no plant.

## Assumptions

- The procedure is the "Restore procedure" section of the workspace format guide in `docs/architecture/README.md`.
- The workspace command line offers every step the procedure names (health, export, backup, restore, validate, history,
  library resolve and forget); studio menu steps have their own tests (`test_studio_restore`, `test_studio_backup`).
- The predecessor MG-572 is passed; MG-335 (health), MG-347/349 (backup and restore) and the library commands exist.
