# Feature Specification: MG-005 SpecKit bootstrap

**Feature Branch**: `main` (spec directory `005-mg-005-speckit-bootstrap`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-005 SpecKit bootstrap: Initialize actual Claude integration, pin SpecKit version and create constitution. Acceptance: Installed command map verified and feature smoke artifacts produced."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which script flavor should Spec Kit use? → A: Python (owner instruction during this session).
- Q: Are per-feature git branches required? → A: No; spec directories bind features, commits stay on main (reversible).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Agent uses the real installed workflow (Priority: P1)

The installed command set is mapped to the plan's logical steps, pinned, and its constitution exists.

**Why this priority**: The plan requires the actual Spec Kit workflow, not fictitious commands.

**Independent Test**: Command map lists each installed skill and its scripts; scripts run successfully.

**Acceptance Scenarios**:

1. **Given** the repository, **When** the command map is read, **Then** every logical step maps to an installed command

### User Story 2 - Feature smoke artifacts exist (Priority: P1)

At least one feature has a full artifact set produced by the workflow.

**Why this priority**: Proves the workflow end to end.

**Independent Test**: MG-001 directory contains spec, plan, research, data-model, contracts, quickstart, checklists, tasks.

**Acceptance Scenarios**:

1. **Given** MG-001, **When** its directory is listed, **Then** all workflow artifacts are present

### Edge Cases

- Skills installed mid-session are not loadable until reload: steps executed from SKILL.md and recorded.
- Init must not overwrite existing files: dry run in a scratch copy first.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Spec Kit version and integration MUST be pinned and recorded.
- **FR-002**: Initialization MUST preserve existing repository files.
- **FR-003**: A command map MUST relate each logical step to the installed command and scripts.
- **FR-004**: The constitution MUST encode the AutoCreator principles.
- **FR-005**: A feature binding helper MUST create spec directories and bind the active feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10/10 installed skills listed in the map.
- **SC-002**: MG-001 artifact set complete (8 artifact types).
- **SC-003**: 0 pre-existing files modified by init (verified by comparison).

## Assumptions

- Spec Kit network access is not needed (bundled templates).
