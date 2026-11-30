# Feature Specification: MG-068 Model plugin protocol

**Feature Branch**: `main` (spec directory `068-mg-068-model-plugin-protocol`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-068 Model plugin protocol: Define isolated optional worker protocol and capability/license manifest, version and resource negotiation. Acceptance: Mock worker handles crash, timeout and cancellation; no model required for core."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Isolation mechanism? → A: Separate process, JSON lines over stdin/stdout, versioned handshake, request timeout kill, output byte limit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Isolated worker protocol (Priority: P1)

Optional workers declare capabilities, license and resources; the host handles crash, timeout and cancellation; the core never needs a model.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Mock worker: handshake/result, protocol mismatch refused, crash, hang killed <5 s, bad JSON, missing binary, cancellation.

**Acceptance Scenarios**:

1. **Given** a hanging worker, **When** requested, **Then** timeout and process terminated

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Workers MUST negotiate a protocol version.
- **FR-002**: Crashes, timeouts and cancellation MUST yield typed errors.
- **FR-003**: Output MUST be size-limited.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 failure modes verified.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
