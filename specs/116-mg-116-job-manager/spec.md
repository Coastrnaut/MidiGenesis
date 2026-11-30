# Feature Specification: MG-116 Job manager

**Feature Branch**: `main` (spec directory `116-mg-116-job-manager`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-116 Job manager: Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry. Acceptance: UI remains responsive; cancellation yields no corrupted state."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Threading? → A: Jobs run on a bounded QThreadPool with cancel flag, timeout and retry; results are applied on the GUI thread only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Job manager (Priority: P1)

Long compose/export jobs run in the background with progress, cancel, timeout and retry.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: jobsResponsiveCancelTimeoutRetry: event loop ticks during jobs; cancel leaves document identical; timeout and retry states.

**Acceptance Scenarios**:

1. **Given** a job cancelled, **When** it stops, **Then** the document JSON is unchanged

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The UI MUST remain responsive during jobs.
- **FR-002**: Cancellation MUST NOT corrupt state.
- **FR-003**: Timeouts and retries MUST be reported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Document unchanged after cancel.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
