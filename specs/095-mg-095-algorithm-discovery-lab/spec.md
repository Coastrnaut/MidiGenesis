# Feature Specification: MG-095 Algorithm discovery lab

**Feature Branch**: `main` (spec directory `095-mg-095-algorithm-discovery-lab`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-095 Algorithm discovery lab: Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow. Acceptance: Example reviewed algorithm progresses through all gates; no runtime unchecked code execution."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Runtime code execution? → A: Never: strategies are compiled C++; promotion emits a manifest for a reviewed source change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Algorithm discovery lab (Priority: P1)

A proposal-to-promotion workflow with tests, 100-candidate audition, revision and named review.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: golden_angle_melody passes every gate; skipped gates refused; revision invalidates evidence; alias rejected; rejected review blocks promotion.

**Acceptance Scenarios**:

1. **Given** a clone of contour_arch, **When** tested, **Then** alias failure

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every gate MUST be enforced in order.
- **FR-002**: Aliases of builtin strategies MUST fail.
- **FR-003**: Promotion MUST NOT mutate the catalog.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 workflows verified.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
