# Feature Specification: MG-090 Musical crossover

**Feature Branch**: `main` (spec directory `090-mg-090-musical-crossover`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-090 Musical crossover: Combine compatible motifs/sections/tracks using explicit alignment and repair. Acceptance: No boundary corruption; crossover lineage and changes logged."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Alignment unit? → A: Whole sections at identical boundaries; tracks align by role; boundary-crossing notes are clipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musical crossover (Priority: P1)

Compatible parents combine sections with explicit alignment and repair; lineage is logged.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Child valid, same length, every note inside one section, log non-empty; incompatible parents refused.

**Acceptance Scenarios**:

1. **Given** parents with different roles, **When** crossed, **Then** refused

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Crossover MUST not corrupt boundaries.
- **FR-002**: Lineage MUST be logged.
- **FR-003**: Incompatible parents MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Boundary check passes.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
