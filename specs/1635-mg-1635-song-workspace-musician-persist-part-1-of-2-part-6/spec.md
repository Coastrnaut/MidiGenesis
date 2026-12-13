# Feature Specification: Rebuilding the song library keeps a damaged list

**Feature Branch**: `feat/b1000-commands`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1635 AC-7: a corrupt library index is reported, and rebuilding keeps a copy of the corrupt file and lists every saved song. Test
`backlog.cap_0228.ac07_library_rebuild_keeps_corrupt_copy` [fail: rebuild deletes the corrupt file, or misses songs].

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Where is the copy? → A: Beside the library file, with `.damaged-` and the time in its name. A later rebuild never replaces an older copy.
- Q: What if the copy cannot be written? → A: The rebuild stops and the damaged file stays as it is.
- Q: Which songs are listed? → A: Every song in the folders given with `--root`. A damaged list cannot say which songs lay elsewhere, so the command says that
  "last opened" times and songs outside these folders may be in the kept copy only.
- Q: A library written by a newer version of the program? → A: This version cannot read it, so it is kept in the same way.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing is lost when the list is damaged (Priority: P1)

A musician's library file is damaged by a crash. They rebuild it, get all their songs back, and still have the old file if something is missing.

**Why this priority**: today the damaged file is replaced and gone.

**Independent Test**: damage a library file, rebuild it, and compare the copy with the damaged bytes.

**Acceptance Scenarios**:

1. **Given** a damaged library file, **When** the list is asked for, **Then** the damage is reported (exit 3) and the file keeps its bytes.
2. **Given** the same file and two folders with songs, **When** the library is rebuilt, **Then** a file beside it holds exactly the damaged bytes, its path is
   printed, and every song of both folders is listed.
3. **Given** a library that is in order or missing, **When** it is rebuilt, **Then** no copy is made.
4. **Given** that the copy cannot be written, **When** the library is rebuilt, **Then** it is refused (exit 3) and the damaged file keeps its bytes.

### Edge Cases

- The copy is made but the new library cannot be written: refused (exit 3); the sentence names the copy.
- Two rebuilds in the same second, each with a damaged file: two copies.
- 99 copies in the same second: the next rebuild is refused and the damaged file stays.
- None of the folders exists: refused as today, and no copy is made.
- A library file larger than the reading limit counts as damaged and is copied completely.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A damaged or unreadable library file MUST be reported by every library command and never changed by one that only reads.
- **FR-002**: `library rebuild` MUST keep a byte-for-byte copy of such a file before it writes the new one.
- **FR-003**: The copy MUST NOT replace any file.
- **FR-004**: When the copy fails, the library file MUST stay as it was and the command MUST say why.
- **FR-007**: When the new library cannot be written after the copy was made, the error MUST name the copy.
- **FR-005**: The command MUST print the path of the copy, with `--json` as well.
- **FR-006**: The new library MUST list every song found in the given folders.

## Success Criteria *(mandatory)*

- **SC-001**: After a rebuild the damaged bytes still exist in exactly one file.
- **SC-002**: Every song of the given folders is listed.

## Assumptions

- Old copies are not removed by the program; each is at most as large as the library file was.
