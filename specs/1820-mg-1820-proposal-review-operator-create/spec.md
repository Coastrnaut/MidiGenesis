# Feature Specification: A lab preset ships only after the owner's review (MG-1820)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-1820; no lab preset is in the product today, this feature adds the guard)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-1820, AC-1: "ship promoted lab preset after owner review: promoted presets reach product only with recorded owner review." Fail: "preset shipped without review"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No preset slips into the product (Priority: P1)

The generator lab keeps five promoted presets as test data. An agent reviewed them, and their record says that this is not the
owner's approval. If someone copies them into the product, the next test run must say so.

**Why this priority**: it is the whole request.

**Independent Test**: read all files that the product is made from, then try the rule on planted ones.

**Acceptance Scenarios**:

1. **Given** the product's files, **When** they are checked, **Then** none holds a promoted lab preset without the owner's recorded review, and no product code loads the lab's file.
2. **Given** today's presets planted as a product file, **When** it is checked, **Then** it is refused, because the reviewer is an agent.
3. **Given** the same file with the owner as reviewer and a note, **When** it is checked, **Then** it is accepted.

### Edge Cases

- A preset without any reviewer is refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A file of the product that holds promoted lab presets MUST name the owner as reviewer, with a note, for each.
- **FR-002**: Product code outside the lab itself MUST NOT load or promote lab presets.
- **FR-003**: A break of either rule MUST fail the tests, naming the file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 such files and 0 such places in code today.
- **SC-002**: 3 planted cases are refused and the one with the owner's review is accepted.

## Assumptions

- "The owner's review" is recorded in the reviewer field that the lab already has; its text begins with "owner".
- The record can't prove who wrote it; the test makes an unreviewed preset visible, not a forged review.
- A preset whose values are copied by hand into another kind of file is not recognised.
