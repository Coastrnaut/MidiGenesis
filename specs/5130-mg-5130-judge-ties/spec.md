# Feature Specification: A judge's tie is named as a tie (MG-5130)

**Feature Branch**: `feat/small-3-0102` (ledger id MG-5130; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-5130, AC-1: "a planted tie is named as a tie"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A tie is not shown as a winner (Priority: P1)

A judge compares two versions of a song twice, each time with the other version first. Both times it answers that neither is
better. The musician reads the verdict beside the player and must see a tie, and that both readings agree on it.

**Why this priority**: it is the whole request.

**Independent Test**: give the player a reading in which both orders answer tie; read the verdict.

**Acceptance Scenarios**:

1. **Given** both readings answer tie, **When** the verdict is shown, **Then** it says "Judge: tie. Both orders agree" and
   names the answer of each order.
2. **Given** the same readings, **When** the verdict is shown, **Then** it names neither version as the winner and doesn't
   say that the orders disagree.

### Edge Cases

- The two orders pick different versions: this is also shown as a tie, with the words that the orders disagree. It is tested
  already and is not the same case.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When both orders answer tie, the verdict MUST say tie and that both orders agree.
- **FR-002**: That verdict MUST NOT name a winner and MUST NOT say that the orders disagree.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The one planted tie is shown as "Judge: tie. Both orders agree", with both answers.
- **SC-002**: A tie from agreement and a tie from disagreement can be told apart by their words.

## Assumptions

- The ledger's title and scope are only "Judge ties". It is read as the judge that compares two versions in both orders; the
  reviewers named that place as the one that is missing a test.
- No new sentence: the words exist on main and are only tested here.
