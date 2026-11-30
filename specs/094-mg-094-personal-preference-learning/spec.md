# Feature Specification: MG-094 Personal preference learning

**Feature Branch**: `main` (spec directory `094-mg-094-personal-preference-learning`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-094 Personal preference learning: Learn local ranking weights from user choices with reset/export and no external upload. Acceptance: Synthetic preferences alter ranking; reset restores baseline."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Where is data stored? → A: Locally only (export/import JSON); never uploaded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Personal preference learning (Priority: P1)

Ranking weights learn from user choices with reset and export.

**Why this priority**: Evaluation/evolution requirement of the AutoCreator ledger.

**Independent Test**: Synthetic preferences invert ranking; export/import identical; reset restores baseline.

**Acceptance Scenarios**:

1. **Given** 30 synthetic preferences, **When** trained, **Then** ranking changes

### Edge Cases

- Insufficient material yields unknown/typed results, never silent zeros.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Preferences MUST alter ranking.
- **FR-002**: Reset MUST restore baseline.
- **FR-003**: Data MUST stay local.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Reset exact.

## Assumptions

- Metric values are heuristics in [0,1]; genre-appropriate dissonance, repetition and irregularity are allowed via weights.
