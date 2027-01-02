# Feature Specification: The history replay reads sound-rules mark 3 as 3 (MG-5024)

**Feature Branch**: `feat/done-main-0102` (ledger id MG-5024; written after the fact: MG-5322 had already built it)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-5024: "The history replay reads sound-rules mark 3 as 2". AC-1: a planted history with mark 3 replays with mark 3.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unchanged song is not called different (Priority: P1)

A person has a song that was made under sound rules 3. They ask whether its versions still come out the same. The replay used
rules 2, so the unchanged song was reported as different. It must use the rules that the version's own mark names.

**Why this priority**: it is the whole request.

**Independent Test**: replay a history that holds one version of each sound rule.

**Acceptance Scenarios**:

1. **Given** a history with a version marked 3 that differs from the same plan under rules 2, **When** the history is
   replayed, **Then** the version is reported as reproduced.
2. **Given** a history with one version each of rules 1, 2 and 3, **When** it is replayed, **Then** all three are reproduced.
3. **Given** three versions of rules 3 with one note changed in the second, **When** it is replayed, **Then** only the second
   differs, and its part and event are named.

### Edge Cases

- No mark means rules 1; an unknown mark means rules 2, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The history replay MUST use sound rules 3 for a version whose mark is 3.
- **FR-002**: A version with mark 2, without a mark or with an unknown mark MUST be replayed as before.
- **FR-003**: A real change in a version of rules 3 MUST still be reported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 versions of the mixed history are reproduced.
- **SC-002**: Exactly 1 of 3 versions differs when one note of one version was changed.

## Assumptions

- The fault was repaired by MG-5322, recorded as passed (67e6aaa228; its tests came first, e2a8cf23ed). MG-5024 is the
  earlier number for the same fault; this feature adds nothing.
- The archive check with the same mark belongs to MG-5322, the replay report itself to MG-2609.
- A replay only reads; no stored song is changed.
