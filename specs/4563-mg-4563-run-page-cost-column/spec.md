# Feature Specification: The Run page's Cost column shows the cost that the runner stored

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the code was written before the last four steps)

**Input**: MG-4563: "The Run page's Cost column reads cost_usd_eq." The page looked for a name that the runner never writes, so the column was always empty. Addition of 2026-12-25 (V-4): token counts include cached input.

## Clarifications

### Session 2027-01-01

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: What stands in the column when the service reported no cost? → A: "unknown", the word that the page already uses for a usage figure it doesn't have. Never 0.
- Q: And while the song is still under way? → A: Nothing, as today.
- Q: The addition names also AI actions and plan and role sessions. Are they part of this? → A: No. This feature covers the Run page and the record it reads. The other places read other records and are open: an own task keeps them, and the feature isn't recorded as done without them (ruling 658 e).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The cost of each song is visible (Priority: P1)

A person runs a batch of songs and reads on the Run page what each one cost.

**Why this priority**: it is about money, and today the column is empty.

**Independent Test**: run a batch with the practice service, change the stored cost of one song and look at the column.

**Acceptance Scenarios**:

1. **Given** a song with a stored cost of 0.12345, **When** the page shows the batch, **Then** the Cost column reads 0.1235.
2. **Given** a song whose service reported no cost, or a stored cost that isn't an amount, **When** the page shows it, **Then** the column reads "unknown".
3. **Given** a stored cost that is above 0 but too small for four places, **When** the page shows it, **Then** the column reads "< 0.0001", not 0.0000.

---

### User Story 2 - The token count is complete (Priority: P2)

The Tokens column counts the input that the service had cached, too.

**Why this priority**: most of the input of a batch is cached, so the number was far too small.

**Independent Test**: a record with all four counts shows their sum.

**Acceptance Scenarios**:

1. **Given** an answer with new, cached and output tokens, **When** the page shows it, **Then** the Tokens column is the sum of all of them.

### Edge Cases

- A song that was never sent has a stored cost of 0 and shows 0.0000: that is known, not a guess.
- A song that was sent and whose answer never came: it may have cost something, and nobody knows how much. By FR-002 it reads "unknown", not empty; "under way" in FR-004 means only a song that is being made now.
- A song with several attempts shows its last one. What the earlier ones cost isn't in the column.
- A record from before this feature doesn't name its cached input: the column counts what is stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Cost column MUST show the amount that the runner stored for the song's last attempt, with four places.
- **FR-002**: A cost that wasn't reported, is below 0 or doesn't read MUST be shown as "unknown", never as 0 and never as an empty field.
- **FR-003**: An amount above 0 MUST never be shown as 0.
- **FR-004**: A song that is under way or wasn't started MUST have an empty Cost column.
- **FR-005**: A reported cached input MUST be stored with the attempt and counted in the Tokens column.
- **FR-006**: The feature MUST NOT change what is sent, booked or limited.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all tested cases the column equals the stored amount, or says "unknown".
- **SC-002**: No tested case without a reported cost shows 0.

## Assumptions

- The amount is the figure that the service or the program reported to the runner; it is not a bill.
- The words "unknown" and "< 0.0001" in the Cost column wait for the owner's yes (ruling 658 b).
- MG-4562 (the runner's order of files) is on main. MG-4261 gives the same amount to the batch export.
