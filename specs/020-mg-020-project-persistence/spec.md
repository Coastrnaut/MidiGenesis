# Feature Specification: MG-020 Project persistence

**Feature Branch**: `main` (spec directory `020-mg-020-project-persistence`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-020 Project persistence: Save atomic versioned project bundles, undo snapshots and recovery journal. Acceptance: Simulated interruption preserves last valid file; no destructive overwrite."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Backup behavior? → A: Previous valid file kept as <path>.bak on each save.
- Q: Integrity check? → A: SHA-256 of content in the project header; mismatch refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saving never destroys work (Priority: P1)

Projects save atomically with integrity hashes; interrupted writes leave the last valid file; undo snapshots and a recovery journal restore state.

**Why this priority**: Data loss is unacceptable.

**Independent Test**: Simulated interruption, truncation, torn journal tail, undo/redo.

**Acceptance Scenarios**:

1. **Given** a stale temp file from a crashed save, **When** the project is loaded, **Then** the last valid version loads
2. **Given** a torn journal record, **When** recovery runs, **Then** the last complete snapshot is returned

### Edge Cases

- Missing directory: save fails without side effects.
- Truncated project: hash mismatch error.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Saves MUST be atomic (temp + rename) and keep a backup.
- **FR-002**: Projects MUST include a format version and content hash.
- **FR-003**: Corrupted or truncated projects MUST be refused.
- **FR-004**: Undo/redo MUST be bounded and branch correctly.
- **FR-005**: A recovery journal MUST tolerate torn tail records.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: SHA-256 known vectors 3/3.
- **SC-002**: Interruption test preserves last valid file.
- **SC-003**: Undo capacity enforced.

## Assumptions


