# Feature Specification: The recheck of a song index names every changed song (MG-1766)

**Feature Branch**: `feat/small-3-0102` (ledger id MG-1766; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-1766, AC-3: "A command rechecks a song index against the files and reports every sha256 mismatch, even when the file size matches." Fail: "A mismatch is skipped because the size matches."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Changed songs are found although their size is the same (Priority: P1)

An operator keeps a list of songs with size and fingerprint. Later they check the folder against the list. Two songs were
changed without changing their size. The operator needs to hear about both.

**Why this priority**: it is the whole request.

**Independent Test**: list three files with size and fingerprint, change two of them without changing their size, recheck.

**Acceptance Scenarios**:

1. **Given** a list with size and fingerprint and unchanged files, **When** it is rechecked, **Then** no file is reported as
   changed.
2. **Given** two files changed to the same size, **When** the list is rechecked, **Then** the check fails and names both with
   a fingerprint mismatch, and neither with a size mismatch.
3. **Given** the same folder, **When** the list is rechecked, **Then** the unchanged third file is not named.

### Edge Cases

- A list without sizes is read as well; that is tested already.
- A file with another size is reported for its size and for its fingerprint.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recheck MUST compare the fingerprint of every listed file, also when its size equals the listed size.
- **FR-002**: The recheck MUST report every file whose fingerprint differs, not only the first.
- **FR-003**: The recheck MUST end with a failing exit code when a file differs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 files that were changed to an equal size are named; 0 of 1 unchanged files is named.
- **SC-002**: The check ends with the failing code for a mismatch.

## Assumptions

- "Fingerprint" is the sha256 value that the list holds for each file.
- The list with sizes is the form with the three columns path, bytes and sha256. It is the form the program writes itself.
- The test name in the ledger, `backlog.cap_0290.ac03_index_recheck_reports_every_mismatch`, doesn't exist; the new case is
  part of the existing test for lists and indexes.
