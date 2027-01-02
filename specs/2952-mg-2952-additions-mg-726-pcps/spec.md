# Feature Specification: The formatter has its own proof beside the grammar fuzzer (MG-2952)

**Feature Branch**: `feat/done-main-0102` (ledger id MG-2952; written after the fact: the tests were already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2952, an addition to passed MG-726: "Every mutation fails for matching rule; formatting twice stable". AC-1: "Fuzzer coverage assertion does not by itself certify the separate formatter/property suite."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A formatter fault is found although the fuzzer is content (Priority: P1)

A maintainer changes how a plan is printed. The grammar fuzzer only shows that every grammar rule was tried and that broken
text is refused. It says nothing about the formatter, so the formatter needs a test of its own that turns red by itself.

**Why this priority**: it is the whole request.

**Independent Test**: run the formatter property tests without the fuzzer tests.

**Acceptance Scenarios**:

1. **Given** the plan songs, the example plans and 5,000 generated plans, **When** each is formatted twice, **Then** the
   second result equals the first, and the plan that is read back equals the plan that was printed.
2. **Given** a formatter that drops a track's register (planted in the test), **When** the property suite runs, **Then** it
   reports the lost content and shrinks the example to one track.

### User Story 2 - Broken text is refused for the right reason (Priority: P2)

**Why this priority**: it is the fuzzer half of the title, delivered by MG-726 and only confirmed here.

**Independent Test**: run the fuzzer tests alone.

**Acceptance Scenarios**:

1. **Given** ten kinds of damage to a valid plan, 50 cases each, **When** each is read, **Then** each is refused:
   six kinds with their own code, four with any code of the reading stage (mgl.parse.), each within the expected lines.

### Edge Cases

- A text that cannot be read counts as invalid and scores no formatter property.
- A formatter fault that is already recorded must still fail; a recorded fault that no longer fails is reported as stale.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The formatter properties MUST be checked by tests separate from the fuzzer's coverage test, with their own result.
- **FR-002**: The formatter tests MUST check that formatting twice gives the same text and that the plan survives printing
  and reading, over the plan songs, the examples and 5,000 generated plans.
- **FR-003**: A planted formatter fault MUST be found by the formatter tests.
- **FR-004**: Each of the ten damage kinds MUST be refused: six kinds with their own code, four with any code of the
  reading stage (mgl.parse.), each within the expected lines.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The two formatter tests and the three fuzzer tests each have their own line in the gate's log, all passed.
- **SC-002**: 0 formatter faults that are not in the recorded list, over all songs, examples and 5,000 generated plans.
- **SC-003**: 500 of 500 damaged plans are refused: six kinds with their own code, four with any code of the reading
  stage (mgl.parse.), each within the expected lines.

## Assumptions

- "Certify" means that a green coverage result is never taken as proof of the formatter. Nothing in the product changes.
- The fuzzer belongs to MG-726 and the formatter suite to MG-734, both recorded as passed. This feature adds no test; it
  records that the second suite exists, runs in the gate and can fail.
- Keyword theme names in the formatter belong to MG-880.
