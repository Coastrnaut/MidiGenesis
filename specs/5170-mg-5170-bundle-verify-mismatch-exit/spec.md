# Feature Specification: A failed bundle check ends with a failing exit code (MG-5170)

**Feature Branch**: `feat/small-3-0102` (ledger id MG-5170)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-5170, AC-1: "a planted mismatch gives a non-zero exit". Scope: "bundle verify exits 0 on a mismatch". The same fault in the release check (MG-4993, AC-1: "a planted defect gives a nonzero exit and is named") is mended with it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A script stops at a damaged bundle (Priority: P1)

A script checks an evidence bundle and goes on when the program reports success. If a file in the bundle was changed, removed
or added, the script must stop. It reads the exit code, not the printed record.

**Why this priority**: a damaged bundle passes unnoticed today.

**Independent Test**: change one file in a bundle, check it, read the exit code and the record.

**Acceptance Scenarios**:

1. **Given** a bundle with a changed, a removed or an added file, or a changed root, **When** it is checked, **Then** the
   program ends with exit code 5 and still prints the full record that names the difference.
2. **Given** an unchanged bundle, **When** it is checked, **Then** the program ends with exit code 0 and the same record as
   before.

### User Story 2 - A script stops at a release with defects (Priority: P2)

The check of an assembled release has the same fault: it lists defects and reports success.

**Why this priority**: same fault, same cure; the release check also reads the bundle.

**Independent Test**: damage an assembled release, check it, read the exit code and the defects.

**Acceptance Scenarios**:

1. **Given** a release with a defect, **When** it is checked, **Then** the program ends with exit code 5 and names the defect.
2. **Given** an intact release, **When** it is checked, **Then** the program ends with exit code 0.

### Edge Cases

- A missing or unreadable bundle keeps exit code 3, a bundle without its list keeps 5, a missing argument keeps 2.
- Assembling a release reads a bundle check as well. It doesn't use the exit code and is unchanged.
- The command that compares two bundles reports a difference as its answer and keeps exit code 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bundle check MUST end with exit code 5 when the record's outcome is a mismatch.
- **FR-002**: The release check MUST end with exit code 5 when it lists a defect.
- **FR-003**: In both cases the program MUST print the same record as before, which names every difference.
- **FR-004**: An intact bundle and an intact release MUST still end with exit code 0.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 planted bundle mismatches end with exit code 5 and are named.
- **SC-002**: Every planted release defect that the release tests check ends with exit code 5; the intact release with 0.
- **SC-003**: No printed record changes.

## Assumptions

- Exit code 5 is the program's code for a failed validation; the check of a stored history already ends with it.
- No script or other program of the repository runs either check and expects 0 after a mismatch, apart from the tests that
  this feature changes. The older Python form of the check hands the exit code on.
- The older Python program that some tests compare with is frozen and keeps 0; those tests name this one difference.
- Comparing two bundles and checking lineage records also end with 0 when they find a difference. They are not part of this
  feature; they are named in the handover.
