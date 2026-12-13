# Feature Specification: Planted cases for the revision role's refusals

**Feature Branch**: `feat/b1000-studio-edit-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3076 (ledger AC-1): "The near-duplicate (Jaccard distance 0.1) rejection is not asserted; outside-window and
deviation-drop are checked only on kept candidates, not by a planted rejection."

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: May the role be changed to make a check reachable? → A: No. Two helper functions may move to a header so that a test can call them.
- Q: How is the same result planted each time? → A: With the root and fifth bass, which does not use the seed.
- Q: What about the computed distance just below 0.1? → A: It is pinned as it is and reported.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know that a bad variant is thrown away (Priority: P1)

The revision role writes new variants of a few bars and keeps only those that pass its checks. A maintainer wants to see each
of three checks throw a planted bad variant away, with its reason, so that a check that stops working is noticed.

**Why this priority**: today all three could be removed and no test would fail.

**Independent Test**: plant one bad case per check and read the reason.

**Acceptance Scenarios**:

1. **Given** a part whose engine always writes the same notes, **When** a revision is asked for, **Then** every variant is
   thrown away as (almost) unchanged and none is offered.
2. **Given** the same part after its notes were changed by hand, **When** two variants are asked for, **Then** the first is kept
   and each later one is thrown away as too close to an accepted variant.
3. **Given** the same changed part and a problem that is already as small as it can be, **When** a revision is asked for,
   **Then** every variant is thrown away because it does not reduce the problem, and none is offered.
4. **Given** a result in which a note outside the chosen bars differs, **When** the check for the rest of the song reads it,
   **Then** it refuses it.

### Edge Cases

- A note that starts before the chosen bars and sounds into them belongs to the rest of the song.
- Another track inside the chosen bars belongs to the rest of the song.
- A result with a track more or less: refused.
- Two windows without notes: distance 0.
- Nine of ten notes the same: the distance is one tenth, the limit. It is refused today (Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST plant a variant equal to the current bars and assert its refusal and reason.
- **FR-002**: A test MUST plant a variant equal to one already kept and assert its refusal and reason.
- **FR-003**: A test MUST plant a variant that does not reduce the problem and assert its refusal and reason.
- **FR-004**: A test MUST plant changes outside the chosen bars and assert that the check refuses each of them, and that it accepts
  a change inside the bars.
- **FR-005**: A test MUST pin the distance at and around the limit of 0.1.
- **FR-006**: The role's results, reasons and seeds MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Each of the three checks has at least one planted refusal: 3 of 3.
- **SC-002**: Removing any one of the checks makes at least one test fail.

## Assumptions

- No engine can change notes outside the chosen bars, so that check cannot be reached by a planted song. It is tested directly.
- The feature that made the role says a distance of 0.1 is enough. Nine equal notes of ten give a computed value just below 0.1
  and are refused. This feature pins that and does not change it; whether to change it is a separate decision.
