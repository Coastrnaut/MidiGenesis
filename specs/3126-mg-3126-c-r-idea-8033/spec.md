# Feature Specification: No source file claims a measured benefit of tool use (MG-3126)

**Feature Branch**: `feat/done-main-0102` (ledger id MG-3126; written after the fact: the check was already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-3126, from review row R-IDEA-8033: "git grep 'measured a benefit' in src returns no hit; [...] planted run where it does not (test must reject)".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A false claim cannot come back (Priority: P1)

A source comment once said that MG-375 had "measured a benefit" of tool use. MG-375 measured tool calls and token cost, not
a musical benefit. A reader of the source must not find that claim, and a later edit must not bring it back unnoticed.

**Why this priority**: it is the whole request.

**Independent Test**: run the claim check on the repository, then on a folder with the old sentence.

**Acceptance Scenarios**:

1. **Given** the product's source files, **When** the claim check runs, **Then** it finds no hit and says how many files it read.
2. **Given** a folder that holds the old sentence, **When** the claim check runs, **Then** it refuses it and names file and line.

### Edge Cases

- Capital letters make no difference: the planted sentence has "Measured".
- A claim that is split over two comment lines is not found by this check (see Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: No file of the product's source and header folders may contain the words "measured a benefit".
- **FR-002**: The check MUST name the file and the line of a hit.
- **FR-003**: A planted claim MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 hits in the product's source and header files.
- **SC-002**: The planted claim is refused in 1 of 1 runs.

## Assumptions

- The sentence was corrected and the check was added by MG-2220, recorded as passed. This feature adds nothing; it records
  that the second request for the same thing is met.
- The request names only the source folder; the check reads the header folder too.
- The claim split over two lines and other wordings ("tools improve songs") belong to MG-3087.
