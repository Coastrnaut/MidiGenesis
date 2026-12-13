# Feature Specification: A theme keeps its bars in a section of another meter

**Feature Branch**: `feat/language-lane-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1400. A THEME written in 4/4 and placed in a 3/4 section is re-metred: its notes are
regrouped so that every theme bar fits a 3/4 bar and its first note falls on beat 1, instead of crossing bar lines with the
4/4 grouping."

## Clarifications

### Session 2026-12-12

Resolved with reversible defaults under the standing autonomy rule, no owner question.

- Q: How does the compiler know that a theme is written in 4/4? → A: The plan says so with `METER 4/4` inside the theme.
  Until now a theme had no meter at all. Guessing it would change the music of plans that exist today.
- Q: What happens to the time that does not fit? → A: The longest notes of the bar give it up, the last of equal ones
  first. No note is dropped or added, and the order stays.
- Q: And when the new bar is longer? → A: The last note of the bar is held to the bar line.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Use a 4/4 theme in a waltz (Priority: P1)

A musician has a theme in 4/4 and wants it in a 3/4 section.

**Independent Test**: compile a 4/4 theme in a 3/4 section and read the note starts and lengths.

**Acceptance Scenarios**:

1. **Given** a theme that says 4/4 in a 3/4 section, **When** it is compiled, **Then** every written bar takes one 3/4
   bar, its first note is on beat 1 and no note crosses a bar line.
2. **Given** a theme made from it with FROM, **When** it is compiled, **Then** the same holds.

### User Story 2 - Existing plans stay as they are (Priority: P1)

**Independent Test**: compile plans whose themes state no meter.

**Acceptance Scenarios**:

1. **Given** a theme without a stated meter, **When** it is compiled, **Then** its notes are the same as before.
2. **Given** a theme whose meter is the section's, **When** it is compiled, **Then** nothing is regrouped.

### Edge Cases

- A meter change inside the section: each bar of the theme is fitted to the bar it lands in.
- A note that is written across a bar line keeps covering as many bars as it was written over.
- A meter outside the supported values is refused with the same error as the plan's own METER.
- A bar that starts with a rest has the rest on beat 1.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A theme MUST be able to state the meter it is written in; a theme made from another one takes it over.
- **FR-002**: In bars of another length each written bar MUST take exactly one bar of the section, start on beat 1 and end
  at the bar line. A written note over several bars takes the same number of bars.
- **FR-003**: Regrouping MUST keep every note and rest, their pitches and their order.
- **FR-004**: The checks that compare a theme's length with the harmony and the bars MUST use the regrouped length.
- **FR-005**: Themes without a stated meter MUST compile to the same bytes as before.
- **FR-006**: The stated meter MUST survive formatting, the JSON form and decompiling of a kept plan.

### Key Entities

- **Theme**: now with an optional written meter.

## Success Criteria *(mandatory)*

- **SC-001**: In the 3/4 test section 4 of 4 bars have a note on beat 1 and 0 notes cross a bar line. The same theme
  without the stated meter fails this check.
- **SC-002**: All recorded hashes of compiled plans are unchanged.

## Assumptions

- Phrases have no meter of their own. They are placed as written, as before.
