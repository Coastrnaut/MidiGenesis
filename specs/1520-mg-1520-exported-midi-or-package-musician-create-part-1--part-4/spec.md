# Feature Specification: midi-export creates its folder

**Feature Branch**: `feat/b1000-midi-export`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1520: `midigenesis midi-export` with a `--dir` whose folders do not exist creates them and writes the files, as `midigenesis export` does.
Today it stops with `production.no_parent`.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: When are the folders made? → A: After every check of the song and the options, directly before the first file. A refusal then has nothing to
  clean up.
- Q: Does the Studio create folders too? → A: No. It has a folder chooser, and three routes share one tested message for this case.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export into a new folder (Priority: P1)

A musician types `midi-export song.mgproj --dir exports/tuesday` before either folder exists, and finds the files there.

**Why this priority**: the sister command `export` already does this, so the refusal is a surprise.

**Independent Test**: export into two missing folder levels and read the files.

**Acceptance Scenarios**:

1. **Given** a song and a folder path of which two levels are missing, **When** the musician exports, **Then** both folders exist and hold
   the same files, byte for byte, as an export into an existing folder.
2. **Given** a song without any note or controller, **When** it is exported into a missing folder, **Then** the export is refused with
   `production.empty` and no folder was made.
3. **Given** a path where a file stands in place of a folder, **When** the musician exports, **Then** the export is refused with
   `production.no_parent`, the file keeps its bytes and nothing is written.

### Edge Cases

- A write fails half way: the unfinished export and the folders made for it are removed; a folder that was there before, or that something else
  has used meanwhile, stays.
- The folder exists: nothing changes compared with today.
- The Studio window and its guided export still ask for an existing folder; their message explains what to do.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midi-export` MUST create every missing folder of `--dir` and write the export there.
- **FR-002**: Every refusal MUST leave no new folder and no file.
- **FR-003**: A failed write MUST remove the folders that this export made, but only empty ones.
- **FR-004**: A path that runs through a file MUST be refused with `production.no_parent` (exit 3).
- **FR-005**: The Studio routes MUST keep the refusal of a missing folder.
- **FR-006**: The written files MUST be the same, byte for byte, as in an export into an existing folder.
- **FR-007**: The song itself MUST NOT change, and nothing MUST be sent anywhere.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An export into two missing folder levels succeeds at the first try.
- **SC-002**: After each refused export, 0 new folders exist.

## Assumptions

- The musician gives a path on a drive that exists; a missing drive is refused with the system's own reason.
