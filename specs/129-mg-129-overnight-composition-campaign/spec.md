# Feature Specification: MG-129 Overnight composition campaign

**Feature Branch**: `main` (spec directory `129-mg-129-overnight-composition-campaign`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-129 Overnight composition campaign: Run budgeted batch/evolution with checkpoints and resource limits on native Windows. Acceptance: Resume interrupted campaign; report wall time and measured GPU/CPU usage; no fabricated overnight execution."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Was an overnight run performed? → A: No. A real 8-job campaign (about 48 s) was interrupted after 3 jobs and resumed; CPU and GPU were sampled each second. Overnight execution is not claimed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Overnight composition campaign (Priority: P1)

Long unattended campaigns checkpoint after every job, resume after interruption, refuse changed configs or corrupt checkpoints, and report wall time and measured CPU/GPU usage.

**Why this priority**: Release-readiness requirement.

**Independent Test**: test_campaign (8 cases) + cli.campaign_clean/interrupted/resume/resume_missing; real campaign evidence: resumed hashes equal the uninterrupted run (allEqual=true).

**Acceptance Scenarios**:

1. **Given** a campaign stopped after 2 of 4 jobs, **When** resumed, **Then** only the remaining 2 jobs run and final hashes equal an uninterrupted run

### Edge Cases

- Failures report a typed error and never leave partial output in place of earlier valid output.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Checkpoints MUST be atomic and integrity-checked.
- **FR-002**: Resume MUST refuse a changed config.
- **FR-003**: Reports MUST contain measured wall/CPU time; GPU usage measured, not assumed.
- **FR-004**: No fabricated overnight execution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Deterministic resume; measured campaign recorded.

## Assumptions

- Measurements and checks run on the reference Windows 11 x64 host; other environments are reported as not tested.
