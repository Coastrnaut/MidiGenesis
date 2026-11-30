# Feature Specification: MG-047 Section grammar

**Feature Branch**: `main` (spec directory `047-mg-047-section-grammar`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-047 Section grammar: Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms. Acceptance: Exact section lengths, labels and user locks respected."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which forms? → A: 8 templates incl. progressive_trance 16/32/32/16/48/16 = 160 bars; custom 'label:bars' lists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Section planning (Priority: P1)

Forms (intro, verse, chorus, bridge, build, breakdown, climax, outro, custom) are planned with exact lengths and labels; locked sections stay.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Trance template exact; custom parse; invalid forms refused; locked section preserved and contiguous.

**Acceptance Scenarios**:

1. **Given** progressive_trance, **When** planned, **Then** 160 bars in 6 sections

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Section lengths and labels MUST be exact.
- **FR-002**: Custom forms MUST be parsed with validation.
- **FR-003**: Locked sections MUST be preserved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 160/160 bars.
- **SC-002**: 8 templates.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
