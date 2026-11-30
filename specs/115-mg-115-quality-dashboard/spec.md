# Feature Specification: MG-115 Quality dashboard

**Feature Branch**: `main` (spec directory `115-mg-115-quality-dashboard`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-115 Quality dashboard: Show 30+ metrics, adjustable weights and explanations with warnings for missing data. Acceptance: Weight changes recompute ranking without altering notes."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What do weights change? → A: Only the composite score and ranking; notes are never touched.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Quality dashboard (Priority: P1)

Metrics and composite scores are displayed; weight sliders re-rank candidates live.

**Why this priority**: Studio/CLI workflow requirement.

**Independent Test**: variationsAndDashboard: weight change reorders ranking; score JSON unchanged.

**Acceptance Scenarios**:

1. **Given** melody weight raised, **When** applied, **Then** ranking changes, notes identical

### Edge Cases

- Invalid input is rejected with a visible message and leaves the document unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Weight changes MUST recompute ranking only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Notes identical after reweighting.

## Assumptions

- Automated QtTest runs on the offscreen platform; human usability checks are reported separately.
