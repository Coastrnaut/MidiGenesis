# Feature Specification: A repeated pinned run gets new ids however long the song's history is

**Feature Branch**: `feat/g17-audit-faults-2`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5341: "A pinned run repeated on a song with more than 1,000,000 events gets new ids." Acceptance: AC-1 with more than
1,000,000 events a repeated pinned run gets a new unique id; AC-2 smaller songs are unchanged.

## Background

A *pinned run* is a `studio` command with both `--seed` and `--clock` on a song project. It gives the same ids each time it runs on the
same song. So that a second run does not use the ids of the first one again, the program counts the events that the song already stores
at this clock time, and derives the ids from the seed and this count (MG-883).

**The fault**: the count looks only at the 1,000,000 events stored last. When more than that came after the first run, its events are
not seen, the count is too small, and the repeated run uses ids that the song already has. The song refuses them, the command ends with
an error, and trying again gives the same error. Nothing stored is lost.

## Clarifications

### Session 2026-12-29

- Q: Is there a new limit in place of the old one? → A: No. All stored events are counted, as the program already does to work out where
  a song comes from (restored copy or original).
- Q: Do the ids of songs with up to 1,000,000 events change? → A: No. The count is the same there.
- Q: Other places in the program also stop at a number of events. Are they in scope? → A: No. They serve other features and choose no
  ids. They are named in research.md.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The second run works on a very long history (Priority: P1)

A person repeats a command with the same seed and clock on a song that has had more than a million events since the first time.

**Why this priority**: this is the fault. The command cannot succeed today.

**Independent Test**: a stand-in for a song of 1,000,002 events that holds two events at the pinned time, the oldest ones.

**Acceptance Scenarios**:

1. **Given** a song with 1,000,002 events, of which the two oldest are at the pinned time, **When** the count is made, **Then** it is 2.
2. **Given** this count, **When** the ids of the next run are made, **Then** none of them is an id of an earlier run.

---

### User Story 2 - Everyday songs are unchanged (Priority: P1)

**Why this priority**: the promise of repeatable runs rests on it.

**Independent Test**: the checks of MG-883 on small songs, unchanged.

**Acceptance Scenarios**:

1. **Given** a song with a few events, **When** the count is made, **Then** it is the same as before, and so are the ids.
2. **Given** a song without an event at the pinned time, **When** the run starts, **Then** its ids come from the seed alone.

### Edge Cases

- Exactly 1,000,000 events: counted in full before and now.
- The events cannot be read: the run ends with that error, as in MG-883 (FR-008), and writes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The count MUST include every stored event of the song that was created at the pinned time to the millisecond, wherever it
  stands in the history.
- **FR-002**: For a song with up to 1,000,000 events the count, and so every id, MUST be the same as before.
- **FR-003**: Counting MUST write nothing and MUST pass on the error when the events cannot be read.

### Key Entities

- **Event**: a stored line of the song's history with the time it was created.
- **Count at the pinned time**: the number from which the ids of a pinned run are derived, together with the seed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a history of 1,000,002 events with two at the pinned time at its far end, the count is 2.
- **SC-002**: 1,000 ids made for that count share none with the 1,000 ids of the first run or the 1,000 of the second.
- **SC-003**: The older checks for small songs pass unchanged.
- **SC-004**: The check of SC-001 is red on the commit that adds it and green at the tip.

## Assumptions

- Offline and local: no provider, no network, no spend, no privacy change. Tests use made-up events only.
- Evidence: the logs of the tests named in tasks.md, from the gate that records the feature.
- Dependencies: none open. MG-883, which this corrects, is finished; its files stay as they are.
- Out of scope: how fast very long histories are read.
