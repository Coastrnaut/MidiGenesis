# Feature Specification: MG-093 Blind listening evaluation

**Feature Branch**: `main` (spec directory `093-mg-093-blind-listening-evaluation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-093 Blind listening evaluation: Provide randomized A/B and preference capture with original fixtures and rubric. Acceptance: Hide engine identity, persist choices and export anonymized local results."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is human listening simulated? → A: No: sessions are exercised with scripted test choices; real blind listening is a separate pending sub-gate.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind listening (Priority: P1)

Randomized A/B trials hide engine identity, persist choices with a rubric and export anonymized results.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Presentation hides engines; reproducible schedule; rubric validated; save/load; anonymized export leaks nothing.

**Acceptance Scenarios**:

1. **Given** an exported session, **When** inspected, **Then** no engine names or paths

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Engine identity MUST be hidden.
- **FR-002**: Choices MUST persist locally.
- **FR-003**: Exports MUST be anonymized.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Leak checks pass.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
