# Feature Specification: MG-121 Command line

**Feature Branch**: `main` (spec directory `121-mg-121-command-line`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-121 Command line: Generate, validate, analyze, render, export and batch from reproducible CLI config. Acceptance: Exit codes and headless integration tested; same core as GUI."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Exit codes? → A: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation, 6 generation/export failure.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Command line (Priority: P1)

generate, validate, analyze, render, export, batch, reproduce and catalog run headless on mg_core only.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: cli.* CTest entries incl. bad preset (exit 2) and missing file (exit 3); oracle.cli_bundle verifies the CLI bundle.

**Acceptance Scenarios**:

1. **Given** an unknown preset, **When** generate runs, **Then** exit code 2 with a message

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The CLI MUST link only mg_core.
- **FR-002**: Exit codes MUST be documented and tested.
- **FR-003**: CLI and GUI MUST share the same core.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All cli.* tests pass.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
