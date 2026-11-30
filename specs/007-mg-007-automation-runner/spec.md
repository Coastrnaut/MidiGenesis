# Feature Specification: MG-007 Automation runner

**Feature Branch**: `main` (spec directory `007-mg-007-automation-runner`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-007 Automation runner: Implement Windows-native PowerShell or C++ runner for configure/build/test/log capture and resume. Acceptance: Interrupted run resumes without losing evidence or marking pending as passed."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: PowerShell or C++ runner? → A: Windows PowerShell 5.1-compatible script (present on every Windows host).
- Q: How is interruption simulated? → A: A deliberately failing probe step stops the run; resume re-runs only failed/missing steps.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command runs the gate with evidence (Priority: P1)

The runner executes configure/build/test steps, captures raw logs, exit codes, hashes, environment and revision.

**Why this priority**: Evidence must be uniform and automatic.

**Independent Test**: Run the runner; manifest lists each step with exit code and hash.

**Acceptance Scenarios**:

1. **Given** a clean tree, **When** the runner runs all steps, **Then** a manifest with per-step logs and hashes is written

### User Story 2 - Interrupted run resumes safely (Priority: P1)

After an interruption, resume keeps passed evidence, re-runs failed steps and never marks a failed step passed.

**Why this priority**: Long gates get interrupted.

**Independent Test**: Run with a failing probe, then resume.

**Acceptance Scenarios**:

1. **Given** a run stopped by a failing step, **When** it is resumed, **Then** passed steps are skipped with evidence intact
2. **Given** a resume after HEAD changed, **When** resume is attempted, **Then** it is refused as stale source

### Edge Cases

- Logs must be raw bytes, not re-encoded.
- Manifest is persisted after every step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST support named steps (configure, builds, tests, core, install, preflight, repro, ledger, policy).
- **FR-002**: Each step MUST record command, exit code, raw log path, SHA-256, duration and timestamp.
- **FR-003**: The manifest MUST record revision, dirty flag, environment and evidence kind.
- **FR-004**: Resume MUST skip passed steps and re-run failed ones.
- **FR-005**: Resume MUST refuse if HEAD differs from the tested revision.
- **FR-006**: A failed step MUST stop the run with a resume command.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Interrupted-run demo: probe failure recorded with non-zero exit; resume skips 1 passed step and completes.
- **SC-002**: Stale resume refused.
- **SC-003**: 0 steps ever recorded passed with non-zero exit.

## Assumptions

- Windows PowerShell 5.1 present; PowerShell 7 optional.
