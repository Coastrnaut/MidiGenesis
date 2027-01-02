# Feature Specification: Find the engines of one method family (MG-2361)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-2361; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2361, AC-1: "search generator method family @ cli-engines-search-output [extension]."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Only the engines of one kind (Priority: P1)

A person looks for an engine on the command line and wants to see one family only, for example the bass engines.

**Why this priority**: it is the whole request.

**Independent Test**: ask for every family of the full list, one after the other, and compare with the full list.

**Acceptance Scenarios**:

1. **Given** the full list of engines, **When** a family is asked for, **Then** exactly the engines of that family are listed, in the same order, with their number.
2. **Given** a family and a search text, **When** both are given, **Then** every engine listed is of that family.
3. **Given** a family that doesn't exist, **When** it is asked for, **Then** the answer is "0 strategies".

### Edge Cases

- All families together hold every engine of the full list once.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command line MUST list the engines of a named family and no others.
- **FR-002**: The answer MUST give the number of the engines listed.
- **FR-003**: A family and a search text MUST both count when both are given.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every family the answer equals the part of the full list with that family.
- **SC-002**: An answer without the filter, and one with a lost line, are refused by the same comparison.

## Assumptions

- "Method family" is the category that every engine has; the words "engines search output on the command line" mean the command that lists and searches engines.
- The same filter of the tool for AI models is tested since MG-187 (its test asks for the category "bass").
