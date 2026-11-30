# Feature Specification: MG-132 Cross-platform preparation

**Feature Branch**: `main` (spec directory `132-mg-132-cross-platform-preparation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-132 Cross-platform preparation: Keep Qt and core portable while Windows MSVC is release target; document future macOS/Linux/iOS/iPadOS paths. Acceptance: No WSL/MinGW substituted for required Windows build; portability audit only."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is anything built off Windows? → A: No. The audit is evidence-based (grep of platform APIs); only Windows MSVC is built and tested.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cross-platform preparation (Priority: P1)

A portability audit lists Windows-specific code and what macOS/Linux/iOS ports need.

**Why this priority**: Release-readiness requirement.

**Independent Test**: docs/architecture/portability.md: mg_core and CLI free of Windows APIs; sandbox and adversarial worker Windows-only.

**Acceptance Scenarios**:

1. **Given** a future Linux port, **When** planned, **Then** the audit lists the sandbox and test worker as the Windows-only parts

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit MUST be evidence-based.
- **FR-002**: No WSL/MinGW substitution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Audit committed.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
