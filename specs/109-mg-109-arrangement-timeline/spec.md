# Feature Specification: MG-109 Arrangement timeline

**Feature Branch**: `main` (spec directory `109-mg-109-arrangement-timeline`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-109 Arrangement timeline: Render sections, track clips and energy arc with zoom, selection and markers. Acceptance: QtTest verifies selection, scrolling and exact tick mapping."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Tick mapping? → A: Integer pixel<->tick conversion with zoom; round trip exact at every zoom step; selection snaps to bars.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Arrangement timeline (Priority: P1)

Tracks and sections are displayed on a scrolling timeline with bar selection.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: timelineExactTicks: tick->x->tick identity at all zoom levels; selection range and scroll verified.

**Acceptance Scenarios**:

1. **Given** zoom 4x, **When** a bar is selected, **Then** the selection equals exact bar ticks

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Pixel/tick mapping MUST round-trip exactly.
- **FR-002**: Selection MUST map to exact bar boundaries.
- **FR-003**: The timeline MUST scroll for long songs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Round trip exact.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
