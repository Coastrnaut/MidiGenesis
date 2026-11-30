# Feature Specification: MG-089 Musical mutation

**Feature Branch**: `main` (spec directory `089-mg-089-musical-mutation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-089 Musical mutation: Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators. Acceptance: Each mutation respects locks and constraints or rejects candidate."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What if only locked material exists? → A: The mutation is rejected and the candidate unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Musical mutation (Priority: P1)

Phrase, rhythm, chord, octave, arrangement and instrumentation mutations respect locks and constraints.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Each operator applies validly; with everything locked each is rejected with notes unchanged.

**Acceptance Scenarios**:

1. **Given** all tracks locked, **When** mutated, **Then** rejected, unchanged

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Mutations MUST respect locks.
- **FR-002**: Mutated candidates MUST stay valid.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6/6 operators.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
