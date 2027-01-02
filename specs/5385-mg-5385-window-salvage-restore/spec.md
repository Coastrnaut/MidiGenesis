# Feature Specification: The studio offers Salvage restore for a damaged song and shows what was lost (MG-5385)

**Feature Branch**: `feat/night-group-2-ways`

**Created**: 2026-12-31

**Status**: Draft

**Input**: User description: "MG-5385: the way in for MG-1641. When a restore is refused because the copy is damaged, the studio offers
salvage restore; afterwards it shows what was saved and what was lost, also later from the new song."

**Builds on**: MG-1641 (the salvage itself, a library part; recorded together with this, ruling 581), MG-349 (the strict restore), MG-4049
(a damaged song opens read-only).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A way on after a refusal (Priority: P1)

The musician restores a backup, and the studio refuses it because the backup is damaged. Beside the refusal it now says
that salvage restore can make a new song from the versions that can still be read, and that the damaged song isn't changed.

**Why this priority**: Today the refusal is the end, although most versions may be intact.

**Independent Test**: A backup with two damaged versions of seven; the restore is asked for in the real window.

**Acceptance Scenarios**:

1. **Given** a restore refused because the copy is damaged, **When** the studio says so, **Then** the same window offers salvage restore, and Enter and Esc salvage nothing.
2. **Given** a restore refused for another reason (the new folder exists, there is no backup), **When** the studio says so, **Then** it offers no salvage.
3. **Given** a damaged song and no backup, **When** the person chooses File > Salvage Damaged Song and names the two folders, **Then** the same question comes, with the words that a good backup is the better way.

---

### User Story 2 - Know what was lost (Priority: P1)

After the salvage the window lists each lost version, and the person can read that list again later.

**Why this priority**: A song that silently lacks versions is worse than a refusal.

**Independent Test**: The whole text is compared with one written by hand; the new song is then opened in a new window and the report asked for.

**Acceptance Scenarios**:

1. **Given** a salvage, **When** it is done, **Then** the window gives the number of versions of the damaged song and how many were saved, were the same as the one before, or were lost; these add up.
2. **Given** lost versions, **When** the report is shown, **Then** each stands there with number, branch, local time and reason, and the branches that start elsewhere and what isn't carried are named.
3. **Given** the new song, closed and opened again, **When** the person chooses File > Salvage Report, **Then** they read the same report.
4. **Given** a song that no salvage made, **When** they choose it, **Then** the studio says so.

---

### User Story 3 - Nothing is made worse (Priority: P1)

**Why this priority**: The damaged file may be the only one.

**Independent Test**: The bytes of the damaged file before and after; the folders after a refused salvage.

**Acceptance Scenarios**:

1. **Given** any of the ways above, **When** it is over, **Then** the damaged song's file is byte for byte as before.
2. **Given** a salvage that can't be done, **When** it is refused, **Then** the window says why, and no folder is left.

### Edge Cases

- The folder holds no song file: the window says so and asks nothing.
- The file isn't the one its backup recorded: the report says so.
- A damaged song that is open read-only: its folder is where the choice begins; it stays open.
- A damaged song of an older program: the salvage may refuse to open it; the reason is shown.
- Many lost versions: the list scrolls.
- The song tells only a part about a lost version: the line leaves out the rest, never a version 0, an empty branch or a date of 1970.
- Records of the damaged song can't be read, or more versions may be missing than are known: the report says so.
- Saved versions get the person as author and the time of the salvage: the report says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A restore refused because of damage MUST offer salvage restore beside the refusal. The strict restore MUST stay the first way (AC-1).
- **FR-002**: Salvage MUST start only by a click or Space on its button; Enter and Esc MUST change nothing (AC-1).
- **FR-003**: Before it, the window MUST say that a new song is made from the versions that can be read and that the damaged song isn't changed.
- **FR-004**: After it, the window MUST show the counts, every lost version with number, branch, time and reason, the branches that start elsewhere and what isn't carried (AC-2). A version that is missing altogether MUST be listed with what the damaged song still tells about it; when that isn't everything, the window MUST say so and MUST show no number, branch or time in its place.
- **FR-005**: The same report MUST be available from the new song at any later time (AC-3).
- **FR-006**: The damaged file MUST stay as it was; a refused salvage MUST give its reason and leave no folder (AC-4).
- **FR-007**: The texts MUST be readable by keyboard and assistive technology and MUST hold no path (AC-5).
- **FR-008**: The notice of a damaged song MUST name the way to salvage.

## Success Criteria *(mandatory)*

- **SC-001**: For a song of 7 versions with 2 damaged ones the shown report is the text written by hand: 5 saved, 0 the same, 2 lost.
- **SC-002**: Six ways to press Enter or Esc on the question make no folder.
- **SC-003**: The report read from the new song in a new window is the same text.
- **SC-004**: Planted faults: salvage without the question; the lost versions left out. Each turns a named test red.

## Assumptions

- The report names a branch and says that it starts from an earlier or an empty version. The numbers of the new versions would tell the person nothing.
- The new song isn't opened by itself, as after a restore.
- Known limit: there is no test that ends the studio in the middle of a salvage and starts it again. The library makes the new folder complete or not at all (MG-1641); the window adds no state of its own.
- Only the studio window offers salvage; no command does.
- MG-5174 (reserved earlier, "Salvage window") is the same work; this id carries it.

## Clarifications

### Session 2026-12-31

- Q: Which refusals count as damage? → A: Those about the copy's content: its files, hash, integrity or a version that can't be read. A place that is taken, a version of the program or a disk error is none.
- Q: Can the person stop a salvage under way? → A: No, as with a restore today. The window waits; the damaged file is only read, and a new folder appears only when it is complete.
- Q: Does the notice of a damaged song ask by itself? → A: No. The song opens read-only as before; the notice names File > Salvage Damaged Song.
