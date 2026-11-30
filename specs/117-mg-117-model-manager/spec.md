# Feature Specification: MG-117 Model manager

**Feature Branch**: `main` (spec directory `117-mg-117-model-manager`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-117 Model manager: Display available engines, endpoint/model settings, license warnings and resource limits. Acceptance: No automatic weight downloads or remote calls; unsupported model disabled."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Network? → A: None: no QNetworkAccessManager exists; endpoint status shows 'Not contacted' unless the user tests a loopback endpoint.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Model manager (Priority: P1)

Engines and optional model adapters are listed with license/approval state; unapproved models cannot be enabled.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: modelManagerNoNetworkAndGating: 118 engines listed; neural adapters disabled; non-loopback endpoint rejected; zero network objects.

**Acceptance Scenarios**:

1. **Given** an unapproved adapter, **When** enable attempted, **Then** it stays disabled

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: No automatic downloads or remote calls.
- **FR-002**: Unapproved/unsupported models MUST be disabled.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Zero network objects.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
