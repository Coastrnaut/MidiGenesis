# Feature Specification: Open a song folder that is not in the recent list (extends MG-334 Library integration)

**Feature Branch**: `feat/r7-g029-song` (spec folder `specs/2446-mg-2446-extends-mg-334-library-integration`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2446. Extends the passed MG-334 Library integration. Source R8-173 (CX011-0052: move an existing song folder outside recents and open it; the folder-picker path is distinct from recent-entry suggestions). AC-1: open song folder outside recent @ open-project-dialog. Test backlog.r8_173.ac01; planted: MG-334 behaviour reverted so the ask fails. The open-project dialog window belongs to another slot: this feature delivers the folder check the dialog uses and the command-line path that records a picked folder; the dialog wiring is a split."

## Clarifications

### Session 2026-12-22

- Q: When the person picks a folder inside a song folder, should the song above it open by itself? → A: No; the pick is refused with the song folder's name, so nothing opens that the person did not pick.
- Q: Which exit codes do the wrong-folder answers give at the command line? → A: A missing folder gives the existing not-found I/O exit (3); every other wrong kind gives the refused exit (7); no new exit code.
- Q: Are importable files counted in subfolders too? → A: No; only files directly in the picked folder are counted.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Open a song folder that is not in the recent list (Priority: P1)

A person moved a song folder (or copied one from another computer) and it is not among the recent songs. They pick the
folder by hand. The song opens, and it is recorded in the library under its own identity: one entry, with the new
location, at the top of the recent list. If the song was in the library under its old location, that entry is updated
rather than a second entry being added.

**Why this priority**: It is the acceptance (AC-1): opening by folder works for a song the recent list does not know.

**Independent Test**: Create a song, record it as opened, move its folder, record the moved folder as opened; check one
entry with the new location and the same identity, first in the recent list.

**Acceptance Scenarios**:

1. **Given** a song folder never seen by the library, **When** the person picks it, **Then** it is recorded with its
   identity and title and is first in the recent list.
2. **Given** a song in the library whose folder was moved, **When** the person picks the folder at its new place,
   **Then** the library has one entry for that identity, at the new location, marked found, first in the recent list.

---

### User Story 2 - A picked folder that is not a song gets a plain answer (Priority: P2)

The person picks the wrong folder: a folder inside a song folder, a folder with old project or MIDI files but no song,
an empty or unrelated folder, a folder that no longer exists, or a file. Instead of a technical error, they get one plain
sentence saying what the folder is and what to do (open the song folder above it by name, or use Import for the old
files). The library is not changed.

**Why this priority**: Picking by hand is error-prone; the answer must not be a database error or a silent guess.

**Independent Test**: Pick each wrong kind of folder; check the reason code, the sentence and that the library file is
unchanged.

**Acceptance Scenarios**:

1. **Given** a folder inside a song folder, **When** it is picked, **Then** the answer names the song folder above it
   (by folder name) and the library is unchanged.
2. **Given** a folder holding old project or MIDI files and no song, **When** it is picked, **Then** the answer says it
   holds N files that can be imported with Import and the library is unchanged.
3. **Given** an empty or unrelated folder, a missing folder, or a file, **When** it is picked, **Then** each gets its own
   reason and sentence and the library is unchanged.

### Edge Cases

- The recent list stays ordered by last opening; picking a folder by hand never removes other entries.
- A picked song folder whose session ended without closing is still recorded, marked interrupted (MG-334 behaviour).
- The folder check reads only names and the song marker file; it never opens or changes a song.
- Sentences name folders by their last name only, never a full path.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Picking a song folder MUST record it in the library with its identity, title and location, and make it first in the recent list, whether or not the library knew it.
- **FR-002**: Picking a song folder whose identity is already in the library at another location MUST update that entry to the new location (one entry per identity), marked found.
- **FR-003**: Before recording, the picked folder MUST be checked and classified as: a song folder, inside a song folder, not a song but holding importable files, not a song, missing, or a file.
- **FR-004**: Every classification other than "song folder" MUST give a stable reason code and one plain sentence that names folders by their last name only, and MUST leave the library unchanged.
- **FR-005**: The "inside a song folder" answer MUST name the nearest enclosing song folder; the "importable files" answer MUST give the number of importable files and point to Import.
- **FR-006**: The check MUST NOT open, lock or change any song.
- **FR-007**: The test `backlog.r8_173.ac01` MUST fail when the MG-334 passed behaviour (no folder check) is restored.
- **FR-008**: At the command line, a missing folder MUST end with exit 3 and every other wrong kind with exit 7; a folder inside a song MUST NOT open the enclosing song.

### Key Entities

- **Folder check result**: the classification, a reason code, one sentence, and (when relevant) the enclosing song folder's name or the count of importable files.
- **Library entry**: MG-334's record of one song identity (location, title, last opened).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A moved song picked by hand ends with exactly 1 library entry for its identity, at the new location, first in the recent list.
- **SC-002**: 6 of 6 folder kinds get a distinct reason; the 5 wrong kinds leave the library file byte-identical.
- **SC-003**: 0 sentences contain a full path.
- **SC-004**: The planted revert makes the acceptance test fail.

## Assumptions

- The open-project dialog window belongs to another slot; it will call the same folder check and show the sentence.
  The dialog wiring is reported as a split.
- "Importable files" are files directly in the picked folder (not in subfolders) in the formats `ws import` reads: old project files, MIDI files, MGL plans and song text files.
- An enclosing song folder is searched for up to 8 folder levels above the picked one.
- Offline; no provider call.
