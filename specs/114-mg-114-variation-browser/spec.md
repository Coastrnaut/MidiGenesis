# Feature Specification: MG-114 Variation browser

**Feature Branch**: `main` (spec directory `114-mg-114-variation-browser`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-114 Variation browser: Compare candidate previews, scores, lineage and alternative melodies/bass/arrangements. Acceptance: Select variant without modifying source; undo and compare tests."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Does selecting a variant change the source? → A: No: variants are copies; applying one is an undoable command.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Variation browser (Priority: P1)

Variants are listed, compared and applied without modifying the source until applied; apply is undoable.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: variationsAndDashboard: browsing leaves the source unchanged; apply then undo restores the original.

**Acceptance Scenarios**:

1. **Given** a variant applied, **When** undo, **Then** the original score returns

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Browsing MUST NOT modify the source.
- **FR-002**: Apply MUST be undoable.
- **FR-003**: A comparison view MUST show differences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Undo restores exactly.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
