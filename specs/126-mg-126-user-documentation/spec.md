# Feature Specification: MG-126 User documentation

**Feature Branch**: `main` (spec directory `126-mg-126-user-documentation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-126 User documentation: Write concise README, build guide, tutorial, engine guide, troubleshooting and example projects. Acceptance: Fresh setup walkthrough and every feature claim linked to test/evidence."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are claims kept honest? → A: A generated feature-evidence table maps every MG ID to its state, tests, evidence and real-validation status; scripts/feature_evidence.py --check detects staleness.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - User documentation (Priority: P1)

README, build guide, tutorial, engine guide, troubleshooting, feature-evidence table and batch examples, each command verified.

**Why this priority**: Release-readiness requirement.

**Independent Test**: Every documented CLI command was executed with matching exit codes; examples run through `batch`; links resolve; feature_evidence.py --check passes.

**Acceptance Scenarios**:

1. **Given** a fresh Windows 11 machine, **When** the build guide is followed, **Then** the presets build and test

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Docs MUST link every feature claim to tests/evidence.
- **FR-002**: Documented commands MUST be verified.
- **FR-003**: Known gaps MUST be stated.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All documented commands executed.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
