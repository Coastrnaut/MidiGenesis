# Feature Specification: MG-134 Acceptance and regression

**Feature Branch**: `main` (spec directory `134-mg-134-acceptance-and-regression`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-134 Acceptance and regression: Run all feature gates, clean configure/build/test, fuzz, package, user journeys and evidence reconciliation. Acceptance: Every mandatory feature passes or explicitly blocked with owner action; mocks never count as real hardware/model/DAW tests."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What does regression cover? → A: Every gate step from an empty build tree: preflight, Debug/Release, Qt-free core, install, clean-PATH launch, CPack ZIP, reproducible rebuild and ledger.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Acceptance and regression (Priority: P1)

A clean regression proves every mandatory feature passes or is explicitly blocked with an owner action.

**Why this priority**: Release-readiness requirement.

**Independent Test**: 15/15 steps green; 55/55 Debug, 55/55 Release, 27/27 core tests; ledger valid.

**Acceptance Scenarios**:

1. **Given** an empty build tree, **When** the full gate runs, **Then** every step exits 0

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every mandatory feature MUST pass or be blocked with an owner action.
- **FR-002**: Mocks MUST NOT count as real model/DAW/device tests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 15/15 steps green.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
