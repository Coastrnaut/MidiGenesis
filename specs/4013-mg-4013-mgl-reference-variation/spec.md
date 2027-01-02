# Feature Specification: The plan language reference says what VARIATION does (MG-4013)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-4013; the line was already corrected on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-4013, AC-1: "the reference says that VARIATION is applied and how ... compiles one short plan with and without the directive and requires the text to agree with the result". AC-2: "the same check covers every directive that the reference calls recorded only".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The writer of a plan can trust "recorded only" (Priority: P1)

A person or a model writes a plan with the reference at hand. Where it says "recorded only", the directive changes no note.
VARIATION was once described that way although it moves notes, so writers left it out.

**Why this priority**: it is the whole request.

**Independent Test**: compile one short plan with and without each such directive and compare the notes.

**Acceptance Scenarios**:

1. **Given** the reference pages, **When** the reader looks up VARIATION, **Then** they say that it moves a share of the engine notes to neighbouring chord tones.
2. **Given** a directive that the reference calls recorded only, **When** it is added to the short plan, **Then** no note changes.
3. **Given** a reference that calls VARIATION, or another directive that changes notes, recorded only, **When** it is checked, **Then** the directive is named as a mistake.

### Edge Cases

- A directive called recorded only that the check has no plan for is a mistake too, so that no new statement goes unchecked.
- The pointer to the generated list of all constructs uses the same words and names no directive; it is left out.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both reference pages MUST say what VARIATION does to the notes.
- **FR-002**: Every directive that a reference text calls recorded only MUST leave all notes of the short plan unchanged.
- **FR-003**: The check MUST read the reference pages and the reference text that is given to a model.
- **FR-004**: A directive called recorded only without a plan to try it on MUST be reported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: VARIATION changes notes of the short plan; the directives called recorded only today (STYLE, FOLLOW) change none.
- **SC-002**: Three planted statements are found: the old VARIATION line, DENSITY as recorded only, and an unknown directive.

## Assumptions

- FOLLOW is tried in the two forms of the statement: on an engine track, and FOLLOW TRACK. On a theme track it acts, and no text says otherwise.
- Other words for the same thing ("changes no note") are not searched.
