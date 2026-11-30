# Feature Specification: MG-073 Anticipatory transformer adapter

**Feature Branch**: `main` (spec directory `073-mg-073-anticipatory-transformer-adapter`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-073 Anticipatory transformer adapter: Evaluate continuation/accompaniment model and training provenance; opt-in only if approved. Acceptance: Mock continuation respects time and conditioning; real evidence separate."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Opt-in? → A: Only after approval of code, weights and training-data provenance.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Anticipatory continuation adapter (gated) (Priority: P1)

Continuation respects the time window and conditioning; real evidence separate.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Mock continuation stays within [from, until); capability report marks mock.

**Acceptance Scenarios**:

1. **Given** continuation bars 16-20, **When** applied, **Then** no notes past bar 20

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Continuation MUST respect its time window.
- **FR-002**: Reports MUST identify mock workers.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Window respected.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
