# Feature Specification: Pairs of close strategies listed for review

**Feature Branch**: `feat/b1000-workspace-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-2142 (ledger AC-3): "Use the existing near-duplicate threshold 0.20 on the seed-set distance; a pair below it
fails the catalog check. Pairs below 0.40 [...] are listed for review and differentiated, not deleted: strategy ids, fixture
hashes and the 250-strategy floor stay."

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Does "differentiated" mean changing the strategies? â†’ A: No; hashes must stay. The report shows both descriptions side by side.
- Q: Are pairs below 0.20 also in the review list? â†’ A: Yes; they fail the check and are listed.
- Q: Is 0.40 itself listed? â†’ A: No; only distances below it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which strategies are close (Priority: P1)

A maintainer of the strategy catalog opens the diversity report and finds the pairs of strategies whose results are close, with
the measured distance and, in words, what each of the two does. They decide whether a pair needs work.

**Why this priority**: the check only fails a pair below 0.20; three pairs lie just above it and nobody is told to look at them.

**Independent Test**: give the list a set of pairs with known distances and compare the rows.

**Acceptance Scenarios**:

1. **Given** pairs with distances below and above 0.40, **When** the report is written, **Then** "Pairs to review" holds exactly
   the pairs below 0.40, closest first, with both ids, the distance and the catalog description of both strategies.
2. **Given** no pair below 0.40, **When** the report is written, **Then** the section says "None."
3. **Given** a listed pair at 0.20 or more, **When** the catalog check runs, **Then** the list alone does not make it fail.
4. **Given** a pair below 0.20, **When** the catalog check runs, **Then** it fails as before, and the pair is listed too.

### Edge Cases

- A pair at exactly 0.40 is not listed; a pair at exactly 0.20 is listed and does not fail.
- Two pairs with the same distance are ordered by their ids.
- A strategy that gives no notes has no distance and is in no pair (existing rule).
- More than 25 pairs to review: all are listed (the existing table of the closest pairs stops at 25).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST have one named review distance, 0.40, next to the near-duplicate distance 0.20.
- **FR-002**: The diversity report MUST have a section "Pairs to review" with every pair below the review distance, closest
  first, equal distances by id, or "None." when there is none.
- **FR-003**: Each row MUST give both ids, the distance and the catalog description of each strategy, so that a reader sees
  how the two differ in intent.
- **FR-004**: A pair below 0.20 MUST still fail the catalog check; a pair from 0.20 up MUST NOT fail it.
- **FR-005**: No strategy, strategy id, output, fixture hash or existing limit MUST change, and no strategy may be hidden.

### Key Entities

- **Review pair**: two enabled strategies, their distance and their two descriptions.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Of six planted distances (0.10, 0.20, 0.30, 0.399, 0.40, 0.70) exactly the first four are listed, in that order.
- **SC-002**: Changed strategies, ids and fixture hashes: 0.
- **SC-003**: With the catalog of the base revision the section lists 3 pairs (by the committed report: 0.281, 0.307, 0.375).

## Assumptions

- "Differentiated" is met in words by the two descriptions. Making the strategies themselves more different would change their
  results and so the fixture hashes, which the record forbids; that is a separate, versioned item.
- The report is a generated file. Writing it means running the catalog program, which is left to the final run of the lead;
  until then the freshness check of the report reads it as stale.

## Dependencies

MG-253 (distance and near-duplicate check).
