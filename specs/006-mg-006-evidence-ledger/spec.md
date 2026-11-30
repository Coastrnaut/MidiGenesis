# Feature Specification: MG-006 Evidence ledger

**Feature Branch**: `main` (spec directory `006-mg-006-evidence-ledger`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-006 Evidence ledger: Create machine-readable sequential feature states, dependencies, hashes, attempts and evidence schema. Acceptance: Validator rejects skipped dependency, fake pass, stale source or missing evidence."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Where is the ledger and which tool validates it? → A: .autonomy/ledger.json validated by scripts/ledger.py (standard-library Python dev tool).
- Q: How is 'stale source' defined? → A: A passing feature's tested revision must exist and be an ancestor of HEAD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ledger cannot record a false pass (Priority: P1)

The validator rejects skipped dependencies, passes without evidence, failed checks, mock-only passes, tampered or missing logs and unknown/stale revisions.

**Why this priority**: Truthful status is constitutional.

**Independent Test**: Run the validator test suite (14 cases).

**Acceptance Scenarios**:

1. **Given** a pass whose predecessor is pending, **When** validation runs, **Then** it is rejected as a skipped dependency
2. **Given** a pass with a tampered log hash, **When** validation runs, **Then** it is rejected

### User Story 2 - Every ID is tracked (Priority: P1)

All 136 IDs exist in order with phase, predecessors, spec path, state and real-validation sub-gates.

**Why this priority**: No silent scope reduction.

**Independent Test**: Validator rejects a ledger missing an ID.

**Acceptance Scenarios**:

1. **Given** a ledger missing MG-136, **When** validation runs, **Then** it is rejected

### Edge Cases

- Blocked predecessor with independent work: allowed only with a divergence note.
- Real-validation sub-gate pass requires non-mock, non-build evidence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ledger MUST contain exactly MG-001..MG-136 with phase, predecessors, spec path, state, attempts, revision, timestamps, checks, evidence, blocker, next action.
- **FR-002**: States MUST be pending, in_progress, pass, blocked or failed.
- **FR-003**: Pass MUST require native evidence with exit codes 0 and matching log hashes.
- **FR-004**: Pass with a non-passed predecessor MUST require a divergence note.
- **FR-005**: Optional real-validation sub-gates MUST be tracked separately and refuse mock evidence.
- **FR-006**: State changes that violate invariants MUST be refused without modifying the ledger.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 14/14 validator tests pass.
- **SC-002**: 136/136 IDs present.
- **SC-003**: 19 real-validation sub-gates tracked separately.

## Assumptions

- Python 3.10+ available for development tooling only.
