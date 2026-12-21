# Feature Specification: A renamed lab output field fails its reader's contract test

**Feature Branch**: `feat/g-lab-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2137 (ledger AC-5): "When a producer renames a field in a JSON contract, the consumer's contract test fails.
Test backlog.cap_0511d.ac01_contract_test_refuses_renamed_field [fail: The renamed field passes the contract test.]"

## Clarifications

### Session 2026-12-21

Answered with documented, reversible defaults (no owner question needed).

- Q: Which JSON contracts? → A: The four `studio lab` outputs that a recorded experiment analysis reads field by field: the
  arm report, the planted-label document, the detection report and the ranking report. The item belongs to the lab tool.
- Q: Which output is tested, a recorded file or a new one? → A: A new one, made by the current product in the test. A
  recorded file keeps the old name after a rename, so it can never show the rename.
- Q: Does an added field fail the test? → A: No. A reader does not use a field it does not know.
- Q: Is an intended rename still possible? → A: Yes. The producer, the reader and the contract row change in one commit.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A rename is caught before a reader breaks (Priority: P1)

A developer renames a field in the output of a lab command. The analysis that reads the field would stop, or skip its rows,
only when the experiment is run. The contract test fails at once and names the command, the field and the reader.

**Why this priority**: this is the whole item. The existing checks of the readers use recorded outputs, which keep the old
name.

**Independent Test**: make the four outputs, rename one listed field at a time in them and run the contract check on each.

**Acceptance Scenarios**:

1. **Given** the current lab outputs, **When** the contract test runs, **Then** every listed field is present with its listed
   kind of value and the test passes.
2. **Given** an output in which one listed field has a new name, **When** the contract check reads it, **Then** the check fails
   and its message holds the command, the old field path and the reader.
3. **Given** an output in which one listed field holds another kind of value, **When** the check reads it, **Then** it fails
   the same way.
4. **Given** an output with one more field, **When** the check reads it, **Then** it passes.

### User Story 2 - The contract stays what the reader reads (Priority: P2)

A maintainer changes a reader so that it no longer reads a listed field. The contract row would then guard nothing.

**Why this priority**: a list that no longer matches its readers gives false confidence.

**Independent Test**: check a contract row whose field name is not in the named reader.

**Acceptance Scenarios**:

1. **Given** every row of the contract, **When** the test runs, **Then** the last field name of the row occurs, in quotes, in
   the source of the reader it names.
2. **Given** a planted row that names a field its reader never mentions, **When** the check runs, **Then** the row is refused.

### Edge Cases

- A field inside a list: it must be present in every element, and a list with no element fails, because nothing was checked.
- A renamed parent object: every listed field below it is reported.
- A malformed contract row, an unknown command or a repeated row fails the test instead of being skipped.
- A lab command that itself fails or prints no JSON fails the test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one contract list with one row per field that a reader takes from the arm, label,
  detection or ranking output: the output, the field path, the kind of value and the reader.
- **FR-002**: The contract test MUST make the four outputs with the current product and check every row against them.
- **FR-003**: A listed field that is absent or renamed, or that holds another kind of value, MUST fail the check with a message
  that names the output, the field path and the reader.
- **FR-004**: The test MUST rename each listed field in turn in a copy of the output and MUST fail unless every rename is
  refused for that field.
- **FR-005**: An added field MUST NOT fail the check.
- **FR-006**: A row whose last field name does not occur in quotes in its reader MUST be refused.
- **FR-007**: A malformed, unknown or repeated row, and a list without elements, MUST fail the test.
- **FR-008**: No lab output, reader or recorded result changes. The test uses development fixtures only, contacts no
  provider and opens no held-out path.

### Key Entities

- **Contract row**: output, field path, kind of value, reader.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the listed fields are found in the outputs of the current product.
- **SC-002**: 100% of the planted renames, one per listed field, are refused, and each message names the old field and its reader.
- **SC-003**: A rename made in the product itself, with nothing else changed, turns the test from pass to fail.
- **SC-004**: Changed product outputs: 0.

## Assumptions

- The readers are the recorded analyses in `tools/evidence/entries`. Python step lists that only pass files on read no field.
- Other JSON outputs have their own checks (interface index, schema checks) and are not part of this item.

## Dependencies

None. Offline; no provider call.
