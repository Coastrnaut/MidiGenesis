# Feature Specification: MG-096 Sandbox experimental generators

**Feature Branch**: `main` (spec directory `096-mg-096-sandbox-experimental-generators`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-096 Sandbox experimental generators: Run untrusted experimental workers in isolated OS environment with no network, restricted files, time/memory caps. Acceptance: Adversarial fixtures denied access or process terminated; if isolation unavailable refuse execution."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: If isolation is unavailable? → A: Execution is refused (typed error).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sandboxed experimental generators (Priority: P1)

Untrusted workers run in an AppContainer with no capabilities inside a Job Object with memory, CPU, wall-time and process limits.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Adversarial fixtures: loopback network denied, user-file write/read denied, spawn denied, memory bomb fails, CPU loop terminated; 5 consecutive green runs after fixing exit-code classification.

**Acceptance Scenarios**:

1. **Given** a worker connecting to a loopback server, **When** sandboxed, **Then** NET_DENIED

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Untrusted code MUST run without network or user-file access.
- **FR-002**: Memory/CPU/time/process limits MUST be enforced.
- **FR-003**: Missing isolation MUST refuse execution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 adversarial cases pass.

## Assumptions

- Windows AppContainer/Job Objects are the isolation mechanism; other platforms refuse execution.
