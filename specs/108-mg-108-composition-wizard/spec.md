# Feature Specification: MG-108 Composition wizard

**Feature Branch**: `main` (spec directory `108-mg-108-composition-wizard`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-108 Composition wizard: Expose natural language prompt and editable genre/key/tempo/duration/complexity/creativity/instruments. Acceptance: User inputs validated; 4/4 bar estimate clearly approximate."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are bar estimates shown? → A: Duration-to-bars is computed for 4/4 and labelled approximate ('≈') in the wizard.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Composition wizard (Priority: P1)

A wizard collects preset, tempo, key, duration, seed and roles, validates them and composes through mg_core.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: wizardValidation: out-of-range tempo/duration rejected; estimate label marked approximate; valid input composes.

**Acceptance Scenarios**:

1. **Given** tempo 999, **When** Next pressed, **Then** an error is shown and nothing composes

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Inputs MUST be validated against the ComposeRequest limits.
- **FR-002**: The bar estimate MUST be labelled approximate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Invalid inputs never reach the generator.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
