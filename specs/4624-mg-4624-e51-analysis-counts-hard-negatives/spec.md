# Feature Specification: The theory-checker analysis counts planted negatives (MG-4624)

**Feature Branch**: `feat/small-3-0102` (ledger id MG-4624)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-4624, AC-1: "a planted hard_negative is counted [planted: today's comparison]". AC-2: "the E51 records and the frozen entry text are unchanged". Ruling 668: a new version of the entry; the recorded run stays reproducible on its own version.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Planted near misses are counted (Priority: P1)

A researcher measures how often the theory checker raises a false alarm. For this, passages with a planted near miss ("hard
negative") lie among the labelled passages. The analysis looks for another word than the one the passages carry, so it counts
none of them. A new analysis must count them.

**Why this priority**: it is the whole request.

**Independent Test**: analyse the labelled practice passages with the new version; read the number of planted negatives.

**Acceptance Scenarios**:

1. **Given** practice passages with planted near misses, **When** they are analysed with version 2, **Then** every rule with
   planted near misses reports their number, and it is not 0.
2. **Given** the same passages and a checker that flags none of the near misses, **When** they are analysed with version 2,
   **Then** the number of false alarms on them is 0 and precision and recall of the checker are unchanged.

### User Story 2 - The recorded run stays as it is (Priority: P1)

The result of the recorded run is cited. Whoever repeats its analysis must get the same numbers.

**Why this priority**: no frozen record may change.

**Independent Test**: analyse a recorded run folder, which names no version; compare with the result before this feature.

**Acceptance Scenarios**:

1. **Given** a run folder that names no version, **When** it is analysed, **Then** version 1 is used: 0 planted negatives, as
   recorded, and the result names no version.
2. **Given** the repository after this feature, **When** the recorded results, the frozen text and its fingerprint are
   compared with the state before, **Then** nothing has changed.

### Edge Cases

- A run folder names a version that the program doesn't know: refused with a clear message; no result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST have two versions. Version 1 is the recorded comparison; version 2 counts a passage as a
  planted negative when its label says "hard_negative".
  A false alarm is a finding on such a passage that its label does not expect.
- **FR-002**: A run folder without a version MUST be analysed with version 1, with a result equal to the one before.
- **FR-003**: New runs MUST name version 2, and their result MUST name it too.
- **FR-004**: An unknown version MUST be refused.
- **FR-005**: No recorded result, frozen text or frozen fingerprint may change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With version 2 all planted negatives of the practice passages are counted; with version 1, 0.
- **SC-002**: The recorded result files and the frozen text are byte for byte the same as before.

## Assumptions

- The near misses of the cadence rule carry an expected answer of their own (another kind of cadence). Giving that answer is
  not a false alarm. Version 1 has no planted negative, so this rule changes nothing there.
- The recorded run is never repeated (owner's rule). This feature changes only the tool.
- The paper calls this experiment "not estimable", so no main number rests on the count.
- The practice passages are the development passages in the repository. The sealed passages are not read.
