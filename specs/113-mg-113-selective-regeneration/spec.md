# Feature Specification: MG-113 Selective regeneration

**Feature Branch**: `main` (spec directory `113-mg-113-selective-regeneration`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-113 Selective regeneration: Regenerate selected track/measure range with context and boundary repair. Acceptance: Four-bar test preserves byte-equivalent events outside selection and all locked tracks."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Determinism? → A: Region regeneration uses seed+region hash; same inputs give identical output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Selective regeneration (Priority: P1)

A selected bar range on chosen tracks is regenerated; everything else is preserved.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: test_edit regenerateRegion: four-bar regeneration preserves byte-equivalent events outside the selection and in all locked tracks.

**Acceptance Scenarios**:

1. **Given** bars 9-12 selected, **When** regenerated, **Then** events outside identical

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Events outside the selection MUST be byte-equivalent.
- **FR-002**: Locked tracks MUST be untouched.
- **FR-003**: Regeneration MUST be deterministic.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Byte-equivalence verified.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
