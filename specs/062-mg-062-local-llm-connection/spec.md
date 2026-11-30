# Feature Specification: MG-062 Local LLM connection

**Feature Branch**: `main` (spec directory `062-mg-062-local-llm-connection`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-062 Local LLM connection: Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration. Acceptance: Mock server tests timeout, cancellation, schema failure and offline fallback."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which endpoints may be contacted? → A: Only http(s) URLs on 127.0.0.1, ::1 or localhost explicitly configured by the user; redirects are not followed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Optional local LLM connection (Priority: P1)

A Qt Network client talks to a user-configured LM Studio-style OpenAI-compatible loopback endpoint with timeout, cancellation and offline fallback.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: In-test mock HTTP server: success, timeout (<5 s), cancellation, HTTP 500, invalid JSON, schema failure, connection refused → algorithmic fallback; remote URLs refused.

**Acceptance Scenarios**:

1. **Given** a remote URL, **When** configured, **Then** refused
2. **Given** no server listening, **When** planning runs, **Then** algorithmic plan with a fallback note

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The client MUST refuse non-loopback endpoints.
- **FR-002**: Timeouts and cancellation MUST abort requests.
- **FR-003**: Schema failures and HTTP errors MUST be reported.
- **FR-004**: Offline operation MUST fall back to the algorithmic planner.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 protocol scenarios pass.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
