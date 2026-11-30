# Feature Specification: MG-034 Phrase development

**Feature Branch**: `main` (spec directory `034-mg-034-phrase-development`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-034 Phrase development: Generate call-response, antecedent/consequent and question-answer phrases. Acceptance: Paired phrase structure and cadence targets verified."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which cadence targets? → A: First phrase open (2nd, 5th or 7th degree); answer resolves to the tonic.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Paired phrases (Priority: P1)

Call-response, antecedent-consequent and question-answer phrases occupy consecutive equal spans with cadence targets.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Each type: spans correct, answer ends on tonic, antecedent ends on the dominant degree.

**Acceptance Scenarios**:

1. **Given** antecedent-consequent, **When** generated, **Then** first ends on degree 5, second on tonic

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Paired phrases MUST occupy consecutive equal spans.
- **FR-002**: The first phrase MUST end open and the second MUST resolve to the tonic.
- **FR-003**: Antecedents MUST end on the dominant degree (half cadence).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3/3 pair types verified.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
