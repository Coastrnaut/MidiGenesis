# Feature Specification: MG-067 AI critic

**Feature Branch**: `main` (spec directory `067-mg-067-ai-critic`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-067 AI critic: Request explainable musical feedback and localized revision proposals. Acceptance: Critic output validated, score provenance retained and no critic opinion treated as fact."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is critic output authoritative? → A: No: critic reports are labelled opinions with source provenance; they never override metrics or locks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Explainable AI critic (Priority: P1)

Critic replies are schema-validated localized issues with explanations and proposals; out-of-song issues are dropped.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Valid issue kept, out-of-range dropped, invalid severity refused, summary bounded.

**Acceptance Scenarios**:

1. **Given** severity 7, **When** parsed, **Then** refused

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Critic issues MUST be validated and localized.
- **FR-002**: Reports MUST be marked as opinion with source.
- **FR-003**: Summaries sent to critics MUST be bounded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Schema verified.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
