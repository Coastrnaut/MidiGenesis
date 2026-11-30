# Feature Specification: MG-077 Hard validation gate

**Feature Branch**: `main` (spec directory `077-mg-077-hard-validation-gate`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-077 Hard validation gate: Validate notes, duration, channels, playable ranges, required tracks and locks before scoring. Acceptance: Invalid candidates excluded with diagnostics; artistic exceptions configurable."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Artistic exceptions? → A: Configurable per role (range exceptions) and via validation options (overlap policy).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hard validation gate (Priority: P1)

Candidates are validated for notes, duration, channels, playable ranges, required tracks and locks before scoring.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Pass; missing role; out-of-range; exception allows; wrong length; lock violation; invalid velocity.

**Acceptance Scenarios**:

1. **Given** a changed locked note, **When** gated, **Then** gate.lock_violated

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Invalid candidates MUST be excluded with diagnostics.
- **FR-002**: Locks MUST be verified against a reference.
- **FR-003**: Exceptions MUST be explicit configuration.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 gate cases pass.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
