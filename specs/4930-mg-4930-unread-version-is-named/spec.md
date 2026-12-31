# Feature Specification: An older version that cannot be read is named (MG-4930)

**Feature Branch**: `feat/mg-4929-4931-named-losses`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "an unreadable older version doesn't silently end the search for what changed; the answer says that the comparison
is incomplete."

## Background

Before a draft is taken into the song, the program looks at older versions to find newer notes that the draft would take out (MG-4737, MG-4929).
When one of those versions is damaged, the search ends there and nothing is said. The person reads that as "nothing goes".

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: Is the promotion refused? → A: No. It is advice, as the rest of the report (FR-004).
- Q: When is it said? → A: Only when the result takes out a note of the song at all. Otherwise nothing can go and no older version is
  needed (FR-005).
- Q: What if the record of the version is damaged too? → A: Then its parents are unknown. The search ends, and the answer says that an older
  version cannot be read (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The search goes on (Priority: P1)

One damaged version lies between the song and the version that the draft was made from. The newer notes are still found and named.

**Why this priority**: it is the loss that the report exists for.

**Independent Test**: a song with a damaged version in the middle, and a draft made from an older one.

**Acceptance Scenarios**:

1. **Given** such a song, **When** the draft is promoted or merged, **Then** the newer notes are named, and also the version that cannot be read.

### User Story 2 - The answer does not claim more than it saw (Priority: P1)

The damaged version is the one that the draft was made from. The newer notes cannot be found; the person is told that.

**Why this priority**: silence would be read as safety.

**Independent Test**: the same song with that version damaged.

**Acceptance Scenarios**:

1. **Given** such a song, **When** the draft is promoted or merged, **Then** the answer says which version cannot be read and that newer notes
   that would go may not be named.
2. **Given** a song in which the record of an older version is lost too, **When** the draft is promoted, **Then** the answer says that an older
   version cannot be read, beside the versions whose numbers are known.
3. **Given** a draft that takes no note out, **When** it is promoted, **Then** the damaged version is not mentioned.

### Edge Cases

- Several damaged versions: all their numbers are named.
- The common starting version itself cannot be read: the merge or promotion is refused before this report. If it becomes unreadable in that
  moment, the answer says "an older version", without its number.
- The song has more than 50 versions: the search ends there, as MG-4737 says; that is a fixed limit and no damage.
- A note that the draft changes counts as taken out, as in MG-4737: the song's own note is no longer there.
- A person who deletes or changes notes on purpose in a song with a damaged version is told too: the program cannot tell the two apart.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An older version that cannot be read MUST NOT end the search; it goes on with the version before it.
- **FR-002**: The answer MUST name the numbers of the versions that could not be read and say that the comparison is incomplete.
- **FR-003**: When it is also unknown which version came before, the search MUST end, and the answer MUST say that an older version cannot be
  read, also when the numbers of other versions are named.
- **FR-004**: The report MUST be advice only.
- **FR-005**: When the result takes out no note, or every version can be read, answers MUST be as before.
- **FR-006**: This MUST hold on every route that reports newer notes (MG-4737, MG-4929).

### Key Entities

- **Unread version**: an older version of the song whose content is damaged or missing, with its number.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With one damaged version in the middle, 100% of the newer notes are still named on the tested routes.
- **SC-002**: With the draft's own version damaged, 0 of the tested routes stay silent.
- **SC-003**: With today's end of the search put back, the test fails.

## Assumptions

- Repairing damaged versions is not part of this feature.
- New visible wording is listed for the owner.
