# Feature Specification: Remove the unused comparison mode in the CI evidence test

**Feature Branch**: `feat/b1000-cleanup-b` (ledger id MG-3463)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Ledger entry MG-3463: the CI evidence test keeps an optional mode that calls a deleted Python program. No test
turns it on.

## Background

The check that records the result of a CI run has seven test cases. When the recorder was rewritten in C++, the test got
a second mode that also ran the old Python program on every case and compared both. That comparison was made once, its
result was recorded, and the Python program was then deleted. The mode stayed. It can't work any more, it makes up almost
half of the script, and a reader has to understand it to understand the test.

## Clarifications

### Session 2026-12-12

Autonomous run: each question was answered with the recommended option; the lead can reverse it.

- Q: Should the script still say that its cases came from the old Python test? → A: Yes, in one sentence; it explains why
  the cases have their names. Nothing about how the comparison worked stays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The test says only what it tests (Priority: P1)

A maintainer who reads or changes the CI evidence test finds the seven cases and the rules they check, and nothing about
a program that no longer exists.

**Why this priority**: it is the whole feature.

**Independent Test**: search the test's folder for the mode's three options and for the deleted program; run the seven cases.

**Acceptance Scenarios**:

1. **Given** the test script, **When** it is searched for the three options of the comparison mode, **Then** nothing is found.
2. **Given** the same seven cases, **When** the test runs, **Then** each case gives the verdict it gave before.
3. **Given** a case that goes wrong, **When** the test runs, **Then** it still names that case and fails.

### Edge Cases

- Someone passes the old option by hand: it is ignored, and the seven cases run as usual.
- A failing case: its name must still reach the final list of failures. The list was also passed on by the removed part,
  so this has to be kept on purpose.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The script MUST no longer contain the three options of the comparison mode, the code behind them, or the
  table rows that only that mode wrote.
- **FR-002**: The seven cases MUST keep their names, inputs, expected exit codes and expected texts, and the rule that a
  refused run leaves no evidence file.
- **FR-003**: A failing case MUST still be named and MUST still make the test fail.
- **FR-004**: The head of the script MUST describe only the options that exist.
- **FR-005**: The registered test, its name and its success text MUST stay as they are.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A search for the three options in the test's folder finds 0 places.
- **SC-002**: 7 of 7 cases are still there, with the same expectations.
- **SC-003**: Nothing outside the script and this folder changes.

## Assumptions

- The record of the one comparison stays where it is, in the evidence of MG-839; this feature doesn't touch it.
- The comments in the recorder's own sources that name the old program as its origin are history and stay.
- The test isn't run now: the one full test run comes when 1,000 features are in.
