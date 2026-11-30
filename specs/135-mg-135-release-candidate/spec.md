# Feature Specification: MG-135 Release candidate

**Feature Branch**: `main` (spec directory `135-mg-135-release-candidate`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-135 Release candidate: Create reproducible release notes, versioned binaries if permitted, checksums and known limitations. Acceptance: Install on clean native Windows and run smoke; do not tag or publish without authorization."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Tag or publish? → A: Neither: requires owner authorization; clean-machine install also pending.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Release candidate (Priority: P1)

A release-candidate ZIP is built and verified; installation on a clean Windows machine and tagging are owner actions.

**Why this priority**: Release-readiness requirement.

**Independent Test**: ZIP built and launched from extraction with Qt/toolchain removed from PATH; clean-machine install not performed.

**Acceptance Scenarios**:

1. **Given** the RC ZIP, **When** installed on a clean machine, **Then** pending owner run

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: RC MUST install on a clean native Windows machine.
- **FR-002**: No tag or publish without authorization.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Blocked pending owner.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
