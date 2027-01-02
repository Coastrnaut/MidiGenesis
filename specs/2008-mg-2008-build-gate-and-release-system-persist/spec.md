# Feature Specification: File names in an evidence manifest have forward slashes (MG-2008)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-2008; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2008, AC-2: "No manifest key contains a backslash; paths are written with forward slashes on every platform." Fail: "A Windows run writes a key with backslashes."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A record made on Windows is read elsewhere (Priority: P1)

A run on Windows lists its result files with their checksums. Someone checks the same files on Linux or a Mac. The names in
the list must be the same there, or every file looks missing.

**Why this priority**: it is the whole request.

**Independent Test**: list the files of a small run folder that is given in the system's own way of writing folders.

**Acceptance Scenarios**:

1. **Given** a file three folders deep, **When** the files of a stage are recorded, **Then** its name is `results/E-01/songs/a.txt`.
2. **Given** the same folder, **When** the bundle of the run is written, **Then** every name in its manifest has forward slashes.
3. **Given** a manifest with one name in the Windows form, **When** the same rule reads it, **Then** it is refused.

### Edge Cases

- A file directly in the run folder: its name has no slash at all.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record of a stage's files MUST name every file relative to the run folder, with forward slashes.
- **FR-002**: The manifest of a bundle MUST name every file with forward slashes.
- **FR-003**: Both MUST hold when the run folder is given with the system's own separators.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In both lists of the test folder no name has a backslash, and both files are found under the expected names.
- **SC-002**: Two planted lists, one with a name as key and one with a name in a row, are refused.

## Assumptions

- "Manifest key" means the name of a file in a list of files with checksums, whether the list is keyed by name or has rows.
- The manifest of a release is made by the same conversion and is not checked here.
- On Linux and the Mac the test can't fail for the named reason, because the system itself writes forward slashes.
