# Feature Specification: Back up, archive and restore a song from the command line

**Feature Branch**: `feat/b1000-commands`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1644 AC-1: `midigenesis_ws` can make a backup, export an archive and restore a backup as a new workspace, without touching the original. Test
`backlog.cap_0232.ac01_ws_cli_backup_restore_as_new` [fail: restore-as-new overwrites the original project].

## Clarifications

### Session 2026-12-13 (after the second reader's review)

- Q: Does the command say what a copy leaves out? → A: Yes, `backup` and the archive export print one line each time, with `--json` as `leftOut`.
- Q: May a song be restored inside the original's folder? → A: No, nowhere inside the folder of any song.

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where does a backup go? → A: Into the `backups` folder of the song, where the Studio puts its own, or into the folder given with `--into`.
- Q: How is an archive made? → A: With `export DIR --out FILE.mgarchive`. It holds the whole song with its history, so `--branch` and `--revision` are refused.
- Q: What does `restore` take? → A: A backup folder or an `.mgarchive` file, and `--into NEWDIR`, which must not exist.
- Q: Can a song be backed up while the Studio has it open? → A: No. The command says who has it open and writes nothing; the Studio makes its own backups.
- Q: Is the restored song a new song for the library? → A: It is a copy with the same identity as the original, as in the Studio. The command says so.
- Q: What about stored AI transcripts? → A: Left out, as in the Studio. There is no option to include them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Get a damaged or lost song back (Priority: P1)

A musician makes a backup, later loses or spoils the song, and restores the backup next to it as a new song.

**Why this priority**: today the command line can tell that a song is damaged, but can do nothing about it.

**Independent Test**: back up a song, restore it into a new folder, and compare the versions and the original's files.

**Acceptance Scenarios**:

1. **Given** a song with several versions, **When** it is backed up and restored into a new folder, **Then** the new song has the same versions and passes
   `validate`, and the song file of the original keeps its bytes during the restore.
2. **Given** the folder of the original (or any folder that exists) as the target, **When** a restore is asked for, **Then** it is refused with exit 7 and
   nothing there changes.
3. **Given** a backup with one changed byte, **When** it is restored, **Then** it is refused with exit 5 and no folder is left behind.

### User Story 2 - One file to take along (Priority: P2)

A musician writes the whole song into one file, takes it to another computer and opens it there.

**Why this priority**: the Studio can do this; scripts cannot.

**Independent Test**: export an archive, restore it, and compare the versions.

**Acceptance Scenarios**:

1. **Given** a song, **When** it is exported to a name ending in `.mgarchive` and that file is restored, **Then** the new song has the same versions.
2. **Given** an archive that exists, **When** it is exported again without `--overwrite`, **Then** it is refused and the old file keeps its bytes.

### Edge Cases

- A folder that is no song, or a missing folder: refused, and nothing is created.
- A file that is neither a backup folder nor an archive: refused with a sentence that names both.
- A restore into the backup folder it reads from, or anywhere inside the folder of a song: refused (exit 7).
- An archive inside the song's own folder: refused, as every export.
- A target whose parent folder does not exist: a backup is restored and the parent folders are made (and taken away again when it fails); an archive is refused
  (exit 3). Both follow the Studio.
- `--label` longer than 120 bytes or with control characters: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `backup DIR [--label TEXT] [--into FOLDER]` MUST write a checked copy of the whole song and print where it is.
- **FR-002**: `export DIR --out FILE.mgarchive` (or `--format archive`) MUST write one checked archive file of the whole song.
- **FR-003**: `restore SOURCE --into NEWDIR` MUST make a new song from a backup folder or an archive, after checking it completely.
- **FR-004**: `restore` MUST refuse a target that exists (exit 7) and MUST leave nothing behind when it fails.
- **FR-010**: `backup` and the archive export MUST print what the copy leaves out, and the documents MUST say it too.
- **FR-011**: `restore` MUST refuse a target anywhere inside the folder of a song (exit 7).
- **FR-005**: None of the three MUST change the original song's versions. `restore` MUST NOT open the original at all.
- **FR-006**: A damaged source MUST be refused with exit 5 and the reason.
- **FR-007**: All three MUST offer `--json`.
- **FR-008**: The advice that `validate` prints for a damaged song MUST name the new command; it says today that there is none.
- **FR-009**: Transcripts and unaccepted AI drafts MUST stay out of an archive, as in the Studio. Nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

- **SC-001**: A restored song has exactly the versions of the original at the time of the backup.
- **SC-002**: After a restore, also a refused one, the original song file has the same bytes as before.

## Assumptions

- Making a backup may write the lock file and the engine's own side files of the original folder, as every opening for writing does; the versions do not change.
