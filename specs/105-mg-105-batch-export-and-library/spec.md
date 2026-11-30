# Feature Specification: MG-105 Batch export and library

**Feature Branch**: `main` (spec directory `105-mg-105-batch-export-and-library`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-105 Batch export and library: Queue multiple candidates, name safely, index SQLite metadata, filter and audition. Acceptance: Concurrent jobs cancel/recover; no path traversal and duplicate IDs resolved."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Concurrency model? → A: Library writes on the calling thread; compose/export jobs on a bounded QThreadPool; cancellation flag per batch.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Batch export and library (Priority: P1)

Multiple candidates queue, export to safely named folders, index in SQLite, filter and audition; jobs cancel and recover.

**Why this priority**: Production export/preview requirement.

**Independent Test**: Dedupe ids/dirs; no traversal; cancelled batch; crash recovery marks running jobs interrupted; migration v1->v2; 10k query < 1 s; confirmed deletes.

**Acceptance Scenarios**:

1. **Given** ../../escape as a name, **When** exported, **Then** folder stays inside the root

### Edge Cases

- Write failures never leave partial results in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Names MUST be sanitized and stay inside the output root.
- **FR-002**: Duplicate ids MUST be resolved.
- **FR-003**: Deletes MUST require confirmation.
- **FR-004**: Interrupted jobs MUST be recoverable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10k-row query under 1 s.

## Assumptions

- Real devices and DAWs are verified separately; automated tests do not claim them.
