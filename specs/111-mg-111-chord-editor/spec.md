# Feature Specification: MG-111 Chord editor

**Feature Branch**: `main` (spec directory `111-mg-111-chord-editor`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-111 Chord editor: Show chord symbols and harmonic timeline; edit progression and inversions. Acceptance: Changes propagate only to authorized regeneration region."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What does a chord change regenerate? → A: Only the authorized bar region; events outside are byte-identical.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chord editor (Priority: P1)

Editing chords marks a region for regeneration and only that region changes.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: chordEditorAuthorizesRegion + test_edit: change in bars 5-8 leaves all other events identical.

**Acceptance Scenarios**:

1. **Given** a chord change in bar 6, **When** applied, **Then** only bars 5-8 regenerate

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Chord changes MUST be confined to the authorized region.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Outside-region events identical.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
