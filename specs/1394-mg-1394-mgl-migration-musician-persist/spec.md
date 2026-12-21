# Feature Specification: Restore the copy made before a file upgrade (MG-1394)

**Feature Branch**: `feat/g-sound-routing` (group branch; spec folder `specs/1394-mg-1394-mgl-migration-musician-persist`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-1394 (source CAP-0104). AC-1: the studio restores the safety copy made before an upgrade and an
automated test covers it. Test `backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety` [fail: planted
workspace-restore-screen where the restore step is skipped].

## Background

When a song written by an older MidiGenesis is opened, the program first keeps a checked copy of the unchanged song and
only then upgrades the file (MG-352). Nothing in the program can use that copy: "Restore Backup as New Workspace" refuses
its folder because it is not an ordinary backup, and nothing tells the musician that the copy exists.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Does a restore replace the open song or make a new song folder? → A: A new folder, like every other restore; the open
  song may hold later work.
- Q: Is there a new menu action or window? → A: No. The existing restore action first lists the song's safety copies.
- Q: Which copies are listed? → A: Those in the open song's own folder. One whose parts or size are wrong is listed as damaged; changed content is found and refused at the restore.
- Q: How is "the same notes" checked? → A: The newest version's stored score bytes and every version id, compared by a
  reader that does not use the restore code.
- Q: What does "file version" mean to the musician? → A: The number of the song file format; shown as "file version 10".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Get the song back as it was before the upgrade (Priority: P1)

A musician opened an old song, the file was upgraded, and the musician wants the state from before the upgrade. They use
File > Restore Backup as New Workspace, choose the copy made before the upgrade from a list, name a new folder, and get a
new song folder with every version and every note of the old song. The open song and the copy stay as they are.

**Why this priority**: It is the acceptance; a safety copy that cannot be restored protects nothing.

**Independent Test**: `backlog.cap_0104.ac01_restore_pre_upgrade_migration_safety` on a song file really written by an
older version, in a temporary folder.

**Acceptance Scenarios**:

1. **Given** a song whose file was upgraded when it was opened, **When** the musician chooses the restore action, **Then**
   the copy made before the upgrade is offered with its date and file version, next to choosing a backup folder.
2. **Given** that copy was chosen and a new folder named, **When** the restore ends, **Then** the new folder opens as a
   song with the same versions and the same notes as the song had before the upgrade.
3. **Given** the song was edited after the upgrade, **When** the copy is restored, **Then** the restored song does not
   contain the later edit, and the open song still does.
4. **Given** any restore, successful or refused, **When** it ends, **Then** the copy and the open song are byte for byte
   (copy) and version for version (song) what they were.

### User Story 2 - Know that the copy exists (Priority: P2)

A musician who looks at Backup Status reads that a copy from before an upgrade is kept, from when, and which action
restores it.

**Why this priority**: The restore is useless to someone who does not know about the copy.

**Independent Test**: Same test, second part (status text before and after an upgrade).

**Acceptance Scenarios**:

1. **Given** a song with one safety copy, **When** Backup Status is opened, **Then** it names the copy's date and the
   restore action.
2. **Given** a song that was never upgraded, **When** Backup Status is opened, **Then** nothing about upgrades is said.

### Edge Cases

- The copy is damaged (changed bytes, missing part, extra file): it is refused, nothing is created, the reason is said.
- The copy was written by a file version newer than this program knows: refused with that reason.
- The target folder exists, or lies inside the copy's own folder: refused; nothing is overwritten and the copy stays valid.
- Several upgrades: every copy is listed, newest first; a damaged one is marked as damaged.
- The restore stops in the middle (disk full, failed check): no half-made song folder is left.
- An ordinary backup is chosen: it is restored exactly as before.
- The musician cancels at the list, the folder choice or the new folder's name: nothing is created or changed.
- The copies folder of the song cannot be read: the choice of a backup folder still works.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio's restore action MUST restore a copy made before a file upgrade into a new song folder, after
  checking the copy completely (its parts, size and checksum, its integrity, and that every stored version can be read).
- **FR-002**: The restored song MUST hold the same versions and the same notes as the copy, and MUST record that it was
  restored and from which copy.
- **FR-003**: The restore MUST NOT write, move or delete the copy or the open song, and MUST NOT overwrite an existing
  folder or create a song inside the copy's folder.
- **FR-004**: A refused or failed restore MUST leave nothing behind and MUST say why, without a file path.
- **FR-005**: For a song that has safety copies, the restore action MUST list them newest first with date and file version
  and MUST keep the choice of any other backup folder; for a song without them the action MUST work as before.
- **FR-006**: Backup Status MUST name the newest safety copy's date, how many are kept, and the action that restores them;
  it MUST say nothing about upgrades when there are none.
- **FR-007**: The command-line restore of a backup folder MUST accept a safety copy folder with the same checks.
- **FR-008**: The list MUST be usable from the keyboard alone and have an accessible name.

### Key Entities

- **Safety copy**: the unchanged song file as it was before an upgrade, with its date, the old and new file version, its
  size and checksum.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a song really written by an older version, 100% of its versions and of the notes of its newest version
  are the same after upgrade, edit and restore.
- **SC-002**: The copy's checksum is the same before and after every restore attempt, successful or refused.
- **SC-003**: In 100% of the refused cases listed under Edge Cases no new folder exists afterwards.
- **SC-004**: The musician reaches the restored song in one menu action and two answers (which copy, which folder).

## Assumptions

- The restored song is upgraded to today's file version in its new folder, because this program works only on that
  version. The untouched old file stays in the safety copy, for use with the older program.
- Safety copies are found in the open song's own folder, where the upgrade puts them; a copy moved elsewhere is restored by
  choosing its folder.
- Safety copies are never removed automatically (MG-352), and this feature adds no way to delete them.
- Depends on MG-352 (makes the copy) and MG-349 (restores an ordinary backup); both are done. No new window.
