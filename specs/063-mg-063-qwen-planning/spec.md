# Feature Specification: MG-063 Qwen planning

**Feature Branch**: `main` (spec directory `063-mg-063-qwen-planning`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-063 Qwen planning: Provide configurable Qwen-family local model profiles, context and model metadata; no hardwired version claims. Acceptance: Plan prompts validated against mock plus optional recorded real run."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Model version claims? → A: None: profiles are generic Qwen-family settings; the model id comes from the user's local server.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Qwen-family profiles (Priority: P1)

Configurable model profiles (context, temperature, top-p, max tokens) apply to the loopback client without hardwired version claims.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Profiles parse/validate/apply; shipped models/profiles/qwen.json states no version claims; real recorded run pending owner endpoint.

**Acceptance Scenarios**:

1. **Given** the shipped profile file, **When** loaded, **Then** valid profiles with no version claims

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Profiles MUST be validated.
- **FR-002**: Shipped profiles MUST NOT claim specific model versions.
- **FR-003**: A real recorded run MUST be tracked separately from mocks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 shipped profiles valid.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
