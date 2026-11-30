# Feature Specification: MG-049 Theme recurrence

**Feature Branch**: `main` (spec directory `049-mg-049-theme-recurrence`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-049 Theme recurrence: Reintroduce motifs with variation and orchestration across distant sections. Acceptance: Motif IDs and similarity reports demonstrate planned recurrence."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How is recurrence demonstrated? → A: Instances report section, start and transform; similarity metric compares interval windows transposition-tolerantly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recurring themes (Priority: P1)

A theme reappears in distant sections with variation and the similarity report shows the planned recurrence.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: 3 instances with ≥2 distinct transforms; similarity 1.0 for the theme, lower for random notes; missing section refused.

**Acceptance Scenarios**:

1. **Given** theme, breakdown, climax, **When** recurred, **Then** original, augmented and octave-up instances

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Recurrences MUST carry the theme's motif ID.
- **FR-002**: Variations MUST differ across sections.
- **FR-003**: A similarity report MUST quantify recurrence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Similarity > 0.99 for exact theme.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
