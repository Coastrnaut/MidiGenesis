# Feature Specification: The genre statistics carry a licence notice (MG-4446)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-4446; the notice was already on main, this feature completes it and adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-4446, AC-1: "the file or a file beside it names source and licence, and every package that holds the numbers holds the notice [planted: notice left out]"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Where the numbers come from, and on what terms (Priority: P1)

Someone finds the genre statistics in our public files and wants to use them. The third-party notices say from which data sets
they were counted and under which licence each of these stands.

**Why this priority**: the owner keeps the file public on this condition (23 December 2026).

**Independent Test**: compare the list of sources inside the statistics file with the notice.

**Acceptance Scenarios**:

1. **Given** the five sources that the statistics file names, **When** the notice is read, **Then** each is named with its licence or terms, or with the words that the source states none.
2. **Given** the number of files counted by source, **When** the notice is read, **Then** it gives their sum.
3. **Given** a package, **When** it is built and checked, **Then** the notices are in it, and the package check asks for them.

### Edge Cases

- A new source in the statistics file without a line in the notice is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The notice MUST name every source that the statistics file lists, with its licence or terms.
- **FR-002**: Where the source states no licence, the notice MUST say so.
- **FR-003**: The notice MUST name the statistics file and the number of files it was counted from.
- **FR-004**: Every package MUST contain the notices, and the package check MUST fail without them.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 sources are named with licence or terms; the number is 22,202.
- **SC-002**: Each planted gap is found: the part left out, each source, each licence, another number, a new source, notices not installed.

## Assumptions

- The notices stand in one file for all third-party material, not beside the statistics file; the notice names that file.
- The packages do not hold the statistics file today; they hold the notices all the same.
- Research proposed on 25 December more than the request asks: web addresses of the licences and a check of other files with such
  numbers. These are not part of this feature.
