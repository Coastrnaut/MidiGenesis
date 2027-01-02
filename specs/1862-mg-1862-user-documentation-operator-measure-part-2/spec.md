# Feature Specification: Every row of the capability map names its workspace

**Feature Branch**: `feat/specs-done-0101`

**Created**: 2027-01-01

**Status**: Done earlier under MG-309 (moved to the C++ check under MG-844); this spec was written afterwards

**Input**: MG-1862, AC-2: "Every panel row in the capability map names its shell workspace (Compose, Edit, Arrange, Analyze,
History or Global), and a row marked not placed fails the check." [fail: a panel row with no workspace, or marked not placed,
passes.]

## Background

Nothing is built under this id. MG-309 ("Information architecture", passed) made the map and its check; MG-844 (passed) moved
the check into the repository's own checking program. The specs are `specs/309-mg-309-information-architecture` and
`specs/844-mg-844-checks-batch-ux-inventory-and-capability`. This spec states only what MG-1862 asks and where the proof is.

## Clarifications

### Session 2027-01-01

Autonomous run: recommended defaults taken, nobody was asked.

- Q: Does the rule hold for panel rows only? → A: No, for every row of the map. Panel rows are among them.
- Q: Is there a special mark "not placed"? → A: No. Only the six names are allowed, so "not placed" is a wrong value like any other.
- Q: Are an empty cell and "not placed" each tried by a planted row? → A: No. The planted row holds "Mixer". The other two fall under the same comparison; a reader confirms that.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No control without a place (Priority: P1)

An operator who keeps the documentation runs the check of the capability map. A row that doesn't say in which workspace the
control is found makes the check fail and is named.

**Why this priority**: a control without a place can't be found by the person who needs it.

**Independent Test**: run the check on the map as it is, then on a copy with a wrong workspace in one row.

**Acceptance Scenarios**:

1. **Given** the map as it is, **When** the check runs, **Then** every row names one of the six workspaces and the check passes.
2. **Given** a copy with another word in the workspace cell of one row, **When** the check runs, **Then** it fails and names
   the row and the value.
3. **Given** a row with an empty workspace cell, or with "not placed" in it, **When** the check runs, **Then** the same happens.

### Edge Cases

- Blanks around an allowed name don't matter; other spellings are refused.
- A control that exists in the window and has no row at all is a different fault; the check reports it as an orphan (MG-309).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every row of the capability map MUST name exactly one of Compose, Edit, Arrange, Analyze, History or Global.
- **FR-002**: The check MUST fail on any other value, an empty cell and "not placed" included, and name the row and the value.
- **FR-003**: The check MUST try itself on a planted row with a wrong workspace and fail if that row passes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the rows of the map name one of the six workspaces.
- **SC-002**: One row with any other value makes the check fail and is named.

## Assumptions

- The name of the test in the ledger row is the name of the existing self-test.
- This is none of the five risk areas (decision 494). The planted row "Mixer" is part of the self-test and runs in every gate;
  for the empty cell and "not placed" a reader's judgement is enough.
