# Feature Specification: The album loop's palette, motif and order checks are proven

**Feature Branch**: `feat/b1000-album-checks`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3062: the checks that the automatic album makes on itself are only proven for copies and for relations between songs. Planned motif above chance,
the palette and the order percentile are not. Reading the code for this feature showed that the recorded percentile is always
empty, so it is also corrected.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: The order report names two percentiles, of the best order and of the album's own. Which one is recorded? -> A: The album's own order, because the loop checks
  the album as it is and doesn't reorder it.
- Q: Does an empty percentile remain possible? -> A: Yes, with fewer than two measured songs. The record then stays empty as today.
- Q: Is a new record version needed? -> A: No. The field, its name and its meaning stay; only its value is now filled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An album that keeps its plan is called satisfied (Priority: P1)

A musician plans an album with a set of instruments and a motif. When the songs keep to both, the automatic run must say so item by item.

**Why this priority**: the run stops when its checks hold, so a check that is silently missing ends the work too early.

**Independent Test**: run the album loop with a palette that covers the songs and a motif that each of them plays, and read the recorded check items.

**Acceptance Scenarios**:

1. **Given** four songs, a palette with every instrument they use and a motif played in each song, **When** the loop checks the album, **Then** the record holds one
   palette item per song and one motif item, all true, beside the six items for pairs, and the run is satisfied without a repair.
2. **Given** that run repeated, **When** the records are compared, **Then** the items and the order percentile are the same.

### User Story 2 - An album that misses its plan is not called satisfied (Priority: P1)

When the songs use other instruments than planned, or the motif is in none of them, the run must say which item fails.

**Why this priority**: a check proven only on good input may never fail.

**Independent Test**: run four songs with a palette none of them keeps and a motif none of them plays.

**Acceptance Scenarios**:

1. **Given** a palette with one instrument that no song uses, **When** the loop checks the album, **Then** all four palette items are false.
2. **Given** a motif that no song plays, **When** the loop checks the album, **Then** its item is false.
3. **Given** these failures, **When** the loop ends, **Then** its outcome is not "satisfied", and the failed items are not among the ones it holds on to.

### User Story 3 - The order percentile is a measurement (Priority: P2)

The recorded check names where the album's order stands among all orders, and nothing passes or fails because of it.

**Why this priority**: a position among orders isn't a judgement of quality.

**Independent Test**: compute the percentile from the run's own songs and compare it with the recorded one.

**Acceptance Scenarios**:

1. **Given** the songs the run ended with, **When** the order report is computed from them again, **Then** its percentile equals the recorded one.
2. **Given** any recorded check, **When** its items are read, **Then** none is about the order.

### Edge Cases

- A motif in one song only can be within chance: the item then says false, by the rule of the motif map. This is why the good plan has it in each song.
- An album without palette and motif: no such item exists, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST run the album loop with a palette and a motif that the songs keep, and check that each expected item exists, is true, and that no other
  item exists.
- **FR-002**: A test MUST run the four development songs as they are with a palette and a motif that they miss, and check that exactly the palette and motif items are false.
- **FR-003**: The test MUST confirm by its own reading of the notes that the motif is, or is not, in the songs.
- **FR-004**: The test MUST check that the outcome is satisfied in the first case and not in the second, and that a failed item is never held.
- **FR-005**: The recorded check MUST name the percentile of the album's own order among all orders, on the scale 0 to 100 of the order report; today the value is
  always empty. The test MUST check that it is such a number, equals the one computed again from the run's songs, and is no item.
- **FR-006**: The first case MUST give equal items and an equal percentile on a second run.
- **FR-007**: The existing checks of the album loop MUST stay.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the good case 11 of 11 items are true (6 pairs, 4 palette, 1 motif).
- **SC-002**: In the bad case exactly 5 of 11 items are false (4 palette, 1 motif).
- **SC-003**: The percentile differs by 0 between the record, the second run and the new computation.

## Assumptions

- The product already makes the palette and motif checks; the feature adds their proof. Only the percentile needs a correction.
- Records of earlier runs keep their empty value. A reader must go on accepting an empty percentile, which also stays right for fewer than two songs.
- The four development songs of the existing album test are used again; for the good plan each of them gets one more part that
  plays the planned motif in its first verse.
- The default relation plan is used, whose key and tempo relations are measured only and give no item, as the existing test states.
