# Feature Specification: MG-084 Prompt adherence

**Feature Branch**: `main` (spec directory `084-mg-084-prompt-adherence`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-084 Prompt adherence: Compare requested key, tempo, genre, structure and instruments to actual result. Acceptance: Explicit constraint mismatch reported and hard requirements not hidden by score."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Hard requirements? → A: Tempo, key, meter, duration and requested instruments are hard; genre is soft.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prompt adherence (Priority: P1)

Requested key, tempo, genre, structure and instruments are compared with the result; hard mismatches are reported, never hidden by the score.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Matching prompt passes; mismatching prompt surfaces ≥2 hard violations; key estimate finds D.

**Acceptance Scenarios**:

1. **Given** a jazz/F# request against a trance song, **When** scored, **Then** hard violations listed

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Adherence MUST list each constraint with requested vs actual.
- **FR-002**: Hard violations MUST be flagged regardless of score.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 reports correct.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
