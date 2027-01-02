# Feature Specification: A cost that Claude Code reported stands in the batch record

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the code was written before this revision of the spec)

**Input**: MG-4261: "A cost that Claude Code reported is stored in the batch record." The part of a song's record that `factory cells` lists (the bench part) had no cost, although the same record named one. Acceptance: AC-1, a reported cost is stored in new records; AC-2, a missing cost stays without a value, never 0; AC-3, old records stay unchanged and every reader copes with both. Research, notes of 2026-12-25 in the ledger: both figures come from one reading of the answer; a cost that isn't a finite number or is below 0 has no value; the billed amount stays without a value, the record of what was sent keeps its bytes, and no limit or sum reads the new figure.

## Clarifications

### Session 2027-01-01

Four questions. Answered with the default that is easiest to change back; no person was asked.

- Q: What counts as "not reported"? → A: A missing number, one that isn't finite and one below 0. Both places of the record then have no value.
- Q: A song that was never sent has a stored cost of 0. What does the bench part say? → A: No value, as before the send. 0 there would mean that the service reported 0.
- Q: Are older records repaired? → A: No. Their figure stands in `cost_usd_eq`; the handbook of the commands says so.
- Q: The program died after the send and the answer was found again on disk. What does the record say? → A: The record stays as it was before the send, so both places have no value. Reading the cost from the found answer isn't part of this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The listed songs name their cost (Priority: P1)

A person lists the songs of a batch and reads what Claude Code said each one would have cost.

**Why this priority**: it is a money record, and the figure was lost.

**Independent Test**: a batch with a practice service that reports a given cost.

**Acceptance Scenarios**:

1. **Given** an answer with a reported cost, **When** its record is stored, **Then** the bench part and the record name the same number, also for a held, refused or failed song.
2. **Given** an answer without a usable cost, **When** it is stored, **Then** both have no value, not 0.
3. **Given** a reported cost of 0, **When** it is stored, **Then** both say 0.
4. **Given** any song of Claude Code, **When** it is stored, **Then** the billed amount has no value, because the subscription bills no single call.

### Edge Cases

- A record of an older version: read as before, with no value in the bench part.
- A song that was never sent: the record's own cost is 0, the bench part has no value. This is the one case where the two differ.
- The practice service: its billed amount stays 0, whatever cost it reports.
- A record written before the send, when the program died: no value in both places.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bench part MUST name the reported cost of the one call, from the same reading as the record's own cost.
- **FR-002**: A cost that wasn't reported, isn't finite or is below 0 MUST have no value, never 0. A reported 0 MUST be 0.
- **FR-003**: The billed amount and the record of what was sent MUST stay as they are.
- **FR-004**: No limit and no sum may read the bench part's cost.
- **FR-005**: Older records MUST stay unchanged and readable.
- **FR-006**: The handbook MUST say where older records keep the figure.

### Key Entities

- **Record of a song**: what one attempt asked, got and cost; its own cost (`cost_usd_eq`) is what the limits read.
- **Bench part**: the short part of that record which the list of songs shows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the six tested cases (an amount, 0, none, below 0, not a number, a failed song) both places have the same content.
- **SC-002**: A reported cost of 0.25 USD appears as 0.25 and the billed amount of Claude Code has no value.

## Assumptions

- MG-3929 is on main. The limits read `cost_usd_eq`.
- A reported cost below 0, which used to make the record unreadable for the limits, now counts at the worst case, like a cost that wasn't reported. That is the careful side.
