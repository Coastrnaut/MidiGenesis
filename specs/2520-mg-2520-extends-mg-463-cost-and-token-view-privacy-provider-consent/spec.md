# Feature Specification: Three-way cost attribution and a cost per completed attempt (MG-2520)

**Feature Branch**: `feat/r7-g003-privacy`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2520 (R8-247), extends the passed MG-463 cost and token view. Part 1: AC-1 (three-way attribution) and
the denominator half of AC-2, in the core view (no panel change).

## Clarifications

### Session 2026-12-22

Autonomous run: documented reversible defaults under the owner's standing rule, not owner approvals.

- Q: Which rows count in the reported-usage bucket? → A: The view's rows whose cost source is `estimate` (usage reported and priced); rows with `reserved_estimate` go to the reservation bucket; rows with `unknown` are counted only; rows with `none` (released) are excluded.
- Q: How is the cost per completed attempt rounded? → A: Integer micro-units, rounded down, shown with the period's currency through the existing cost formatting.
- Q: What is the exact line? → A: "cost by source: R from reported usage (a attempts), V at the reservation (b attempts), u with an unknown cost; C per completed attempt over n completed" with "at least C" for a lower bound and "none (0 completed)" when nothing completed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where the period's cost comes from (Priority: P1)

The person reads, for one budget period, how much of the estimated cost comes from usage the provider reported (priced
with the person's prices), how much is held or charged at a reservation's worst case, and how many attempts have an
unknown cost. Unknown costs are counted and never shown as zero. Attempts released before sending count nowhere.

**Why this priority**: AC-1; today reported-usage and reservation estimates are added into one number.

**Independent Test**: Build a view from fixed attempt rows and read the attribution.

**Acceptance Scenarios**:

1. **Given** rows with a reported-usage cost of 0.30, a reservation-charged cost of 0.50 (an uncertain attempt), one
   attempt with an unknown cost and one released attempt, **When** the attribution is made, **Then** it reports 0.30
   from reported usage (1 attempt), 0.50 at the reservation (1 attempt), 1 attempt with an unknown cost, and the
   released attempt is in no bucket.
2. **Given** the planted MG-463 behaviour (two buckets: everything priced counted as reported usage), **Then** the
   check fails.

### User Story 2 - See the cost per completed attempt (Priority: P1)

The person reads how many attempts completed (a usable answer arrived) and the estimated cost per completed attempt:
the whole period's counted cost divided by the completed attempts.

**Why this priority**: AC-2's denominator; the total alone does not say what one usable answer cost.

**Acceptance Scenarios**:

1. **Given** the rows of story 1 with 2 completed attempts and no unknown cost, **Then** the cost per completed attempt
   is the counted total divided by 2.
2. **Given** an attempt with an unknown cost, **Then** the figure is marked a lower bound.
3. **Given** no completed attempt, **Then** the figure is "none", never a division by zero.

### Edge Cases

- Open attempts (reserved or dispatched) are in the reservation bucket.
- A completed attempt without reported usage is charged at the reservation and sits in that bucket.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The attribution MUST split counted cost into reported usage, reservation estimate and unknown (count).
- **FR-002**: Released attempts MUST be excluded from every bucket and from the denominator.
- **FR-003**: Unknown costs MUST never be shown as zero.
- **FR-004**: The denominator MUST be the completed attempts with no failure; the numerator MUST be the priced counted
  cost (reported usage plus reservation buckets, failed but sent attempts included); the figure MUST be a
  lower bound when any counted attempt has an unknown cost and "none" with zero completed attempts.
- **FR-005**: One plain text line MUST state the three buckets and the cost per completed attempt.
- **FR-006**: Tests MUST make no network connection and no spend.

## Success Criteria *(mandatory)*

- **SC-001**: The story 1 rows give the exact buckets and counts (1 test).
- **SC-002**: The 3 denominator scenarios give the exact figures (1 test).
- **SC-003**: The planted two-bucket behaviour fails the check (1 of 1).

## Assumptions

- Quality alignment (pairing each attempt's cost with the musical result it produced) and showing the line in the cost
  panel are a proposed split part.
- Costs are estimates from the person's prices; the provider's bill is not known locally (MG-463).
