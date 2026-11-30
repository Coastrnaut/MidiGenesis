# Feature Specification: MG-119 Accessibility and polish

**Feature Branch**: `main` (spec directory `119-mg-119-accessibility-and-polish`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-119 Accessibility and polish: Keyboard navigation, accessible names, scaling, high contrast and reduced animation. Acceptance: Qt accessibility smoke and manual checklist recorded."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Manual checklist? → A: Automated accessibility smoke runs in QtTest; the manual screen-reader/keyboard walkthrough has not been performed by a person and is pending.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accessibility and polish (Priority: P1)

Every interactive widget has an accessible name; editors take keyboard focus; high-contrast and reduced-motion options exist.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: accessibilitySmoke: >20 widgets with accessible names; StrongFocus on editors; high-contrast palette; reduced motion disables animation.

**Acceptance Scenarios**:

1. **Given** high contrast enabled, **When** applied, **Then** the base palette is black

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Interactive widgets MUST have accessible names.
- **FR-002**: Editors MUST be keyboard focusable.
- **FR-003**: High contrast and reduced motion MUST be available.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Automated smoke passes; manual checklist pending.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
