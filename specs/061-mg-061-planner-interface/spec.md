# Feature Specification: MG-061 Planner interface

**Feature Branch**: `main` (spec directory `061-mg-061-planner-interface`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-061 Planner interface: Define typed prompt-to-plan provider and validated structured JSON contract. Acceptance: Mock provider yields plan; malformed responses refused and bounded retries."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Retry policy? → A: Configurable bounded attempts; each retry tells the provider why the previous reply was rejected.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Validated prompt-to-plan contract (Priority: P1)

A typed provider interface returns a structured JSON song plan that is strictly validated; malformed replies are refused with bounded retries.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Wrapped JSON accepted; 7 malformed plans refused; flaky mock succeeds on attempt 3; broken mock stops after 2 calls; mock provenance explicit.

**Acceptance Scenarios**:

1. **Given** a provider returning garbage twice then a plan, **When** requested with 3 attempts, **Then** plan accepted, 2 failures reported

### Edge Cases

- Unsafe engine ids (e.g. shell text) refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Plans MUST validate genre, tempo, key, meter, sections, tracks and engines.
- **FR-002**: Retries MUST be bounded.
- **FR-003**: Plan provenance MUST state mock, algorithmic or llm:model@endpoint.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7/7 invalid plans refused.
- **SC-002**: Retry bound respected.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
