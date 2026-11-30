# Feature Specification: MG-118 Project library

**Feature Branch**: `main` (spec directory `118-mg-118-project-library`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-118 Project library: Search, sort, tag, favorite, audition and export compositions from SQLite. Acceptance: Large fixture query and migration tests; deletes require explicit confirmation."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Delete confirmation? → A: A decider callback must return true; default dialog asks explicitly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Project library (Priority: P1)

Projects are listed, searched, favourited and deleted with confirmation from the SQLite library.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: libraryPanelConfirmation: search/favourite filter; refused confirmation keeps rows; accepted deletes one; library 10k/migration tests in MG-105.

**Acceptance Scenarios**:

1. **Given** delete refused, **When** confirm returns false, **Then** row count unchanged

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Deletes MUST require explicit confirmation.
- **FR-002**: Search and filters MUST query the library.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Refused delete keeps data.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
