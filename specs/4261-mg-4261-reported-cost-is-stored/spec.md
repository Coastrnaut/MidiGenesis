# Feature Specification: A cost that Claude Code reported stands in the batch record

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-4261: "A cost that Claude Code reported is stored in the batch record." The part of a song's record that `factory cells` lists (the bench part) had no cost, although the same record named one.

## Clarifications

### Session 2027-01-01

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: What counts as "not reported"? → A: A missing number, one that isn't finite and one below 0. Both places of the record then say "no value".
- Q: A song that was never sent has a stored cost of 0. What does the bench part say? → A: No value, as before the send. 0 there would mean that the service reported 0.
- Q: Are older records repaired? → A: No. Their figure stands in `cost_usd_eq`; the handbook of the commands says so.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The listed songs name their cost (Priority: P1)

A person lists the songs of a batch and reads what Claude Code said each one would have cost.

**Why this priority**: it is a money record, and the figure was lost.

**Independent Test**: a batch with a practice service that reports a given cost.

**Acceptance Scenarios**:

1. **Given** an answer with a reported cost, **When** its record is stored, **Then** the bench part and the record name the same number, also for a held, refused or failed song.
2. **Given** an answer without a usable cost, **When** it is stored, **Then** both have no value, not 0. **Given** a reported 0, **Then** both say 0.
3. **Given** any song of Claude Code, **When** it is stored, **Then** the billed amount still has no value, because the subscription bills no single call.

### Edge Cases

- A record of an older version: read as before, with no value in the bench part.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The bench part MUST name the reported cost of the one call, from the same reading as the record's own cost.
- **FR-002**: A cost that wasn't reported, isn't finite or is below 0 MUST have no value, never 0. A reported 0 MUST be 0.
- **FR-003**: The billed amount and the record of what was sent MUST stay as they are, and no limit or sum may read the bench part's cost.
- **FR-004**: Older records MUST stay unchanged and readable.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In each of the six tested cases both places have the same content.

## Assumptions

- MG-3929 is on main. The limits read `cost_usd_eq`. A reported cost below 0, which used to make the record unreadable for them, now counts at the worst case, like a cost that wasn't reported.
