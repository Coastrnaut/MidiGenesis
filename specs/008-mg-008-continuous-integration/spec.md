# Feature Specification: MG-008 Continuous integration

**Feature Branch**: `main` (spec directory `008-mg-008-continuous-integration`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-008 Continuous integration: Set up Windows CI with cached pinned dependencies and clean builds. Acceptance: CI executes headless tests and publishes logs; no secrets or fake badges."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which hosted image? → A: windows-2022 with the VS 2022 preset (VS 2026 images unverified).
- Q: Is pushing to GitHub authorized? → A: Not yet; CI execution evidence is blocked pending owner push authorization.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every change is built and tested on clean Windows (Priority: P1)

A CI workflow builds Debug and Release with MSVC, runs headless tests and uploads logs, without secrets.

**Why this priority**: Independent clean-machine verification.

**Independent Test**: Workflow run on GitHub shows green jobs and uploaded logs.

**Acceptance Scenarios**:

1. **Given** a push to main, **When** CI runs, **Then** Debug/Release build and test succeed headless and logs are uploaded

### Edge Cases

- No secrets are referenced.
- No status badge is added until a real run passes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workflow MUST build and test Debug and Release with native MSVC x64.
- **FR-002**: Tests MUST run headless.
- **FR-003**: Dependencies MUST be pinned by version and cached.
- **FR-004**: Logs MUST be uploaded as artifacts.
- **FR-005**: The workflow MUST NOT use secrets; README MUST NOT show a CI badge before a real passing run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Workflow file valid; a real run passes (pending authorization).

## Assumptions

- Qt for CI comes from the official Qt archive via install-qt-action pinned to v4 / Qt 6.8.3.
