# Feature Specification: MG-056 L-system composition

**Feature Branch**: `main` (spec directory `056-mg-056-l-system-composition`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-056 L-system composition: Expand grammar into phrases and hierarchical sections under depth/event caps. Acceptance: Known grammar expansion and cap rejection."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Caps? → A: Depth ≤ 64, expansion length cap (default 100000), interpretation event cap.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - L-system composition (Priority: P1)

Grammars expand into phrases under depth/length caps and are interpreted with a musical turtle.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: Algae expansions exact; caps refuse; turtle push/pop restores state; unbalanced brackets refused.

**Acceptance Scenarios**:

1. **Given** algae depth 3, **When** expanded, **Then** ABAAB

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Expansion MUST be exact and capped.
- **FR-002**: Interpretation MUST support note/rest/step/push/pop/duration symbols.
- **FR-003**: Unbalanced brackets and budget overflow MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 expansions exact.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
