# Feature Specification: MG-037 Markov melody

**Feature Branch**: `main` (spec directory `037-mg-037-markov-melody`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-037 Markov melody: Train small local transition tables from original or approved examples; provide order controls. Acceptance: Known transition counts, reproducible sampling, no unapproved corpus."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which training data is allowed? → A: Only sequences marked original or approved:<id>; anything else is refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Local Markov melodies (Priority: P1)

Small local interval transition tables train from approved examples with order control and reproducible sampling.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Known counts for a 2-sequence fixture; identical samples for a seed; unapproved provenance refused.

**Acceptance Scenarios**:

1. **Given** a scraped sequence, **When** training runs, **Then** refused

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Training MUST count interval transitions for orders 1..4.
- **FR-002**: Sampling MUST be reproducible and range-bounded.
- **FR-003**: Unapproved corpora MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Exact counts.
- **SC-002**: Provenance gate verified.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
