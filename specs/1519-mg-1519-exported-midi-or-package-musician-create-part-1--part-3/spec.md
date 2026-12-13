# Feature Specification: a velocity curve for a section

**Feature**: MG-1519 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: CAP-0172 AC-3

## Background

A song plan has ENERGY, which makes a section somewhat louder or softer than the engines play it. A musician who wants a section to grow from
velocity 50 to 100 cannot say so.

## Clarifications

### Session 2026-12-13

The lead decided in advance that the documented default is taken where it can be changed later.

- Q: One curve per section, or one per track? → A: per section, with a start and an end value; this is the smallest form that meets the request.
- Q: What does a note follow? → A: the mean velocity of each bar follows the curve; accents inside the bar stay.
- Q: Which wins, ENERGY or the curve? → A: the curve.
- Q: Do exact notes of the person and locked notes count in the mean of a bar? → A: no; the curve is measured on the notes it may change.
- Q: Does a section that is made again alone get the same curve? → A: yes; the curve depends only on the bars of its section.

## User Scenarios & Testing

### User Story 1 - The section grows as written (Priority: P1)

**Why this priority**: this is the whole request.

**Independent Test**: a plan with a curve from 50 to 100 over eight bars; compare the mean velocity of each bar.

**Acceptance Scenarios**:

1. **Given** a section of eight bars with a curve from 50 to 100, **When** the song is made, **Then** the mean velocity of every track in every bar is
   within one step of the straight line from 50 in the first bar to 100 in the last bar.
2. **Given** a bar with accents, **When** the curve is applied, **Then** the louder notes are still the louder ones.
3. **Given** another section without a curve, **When** the song is made, **Then** its velocities are as before.

### Edge Cases

- One bar: it gets the start value.
- The accents would pass 1 or 127: they are made smaller until all fit; the mean stays.
- ENERGY or TENSION in the same section: the curve is applied after them and decides how loud each bar is.
- A bar without notes: nothing happens.
- An end value without a start value: the plan is refused.
- Notes of an upbeat before the section (MG-1478): they get the start value as a bar of their own.
- A value outside 1 to 127: the plan is refused.

## Requirements

### Functional Requirements

- **FR-001**: A section of a plan MUST be able to name a start and an end velocity, 1 to 127; one value alone means the same value in every bar.
- **FR-002**: For every track the mean velocity of the notes that start in a bar, without exact notes of the person and locked notes, MUST be
  within one step of the curve at this bar.
- **FR-003**: Inside a bar a note that was louder than another MUST NOT become softer than it.
- **FR-004**: Starts, lengths and pitches MUST NOT change.
- **FR-005**: Exact notes of the person (PATCH) and locked notes MUST keep their velocity.
- **FR-006**: Plans without a curve MUST give the same notes and hash as before.
- **FR-007**: The text form and the JSON form of a plan MUST both carry the curve and keep it.

## Success Criteria

- **SC-001**: In the test plan, which has no exact or locked notes, 100 percent of the bars with notes are within one step of the curve.
- **SC-002**: All fixed hashes of older plans stay.

## Assumptions

- "Follow the curve at every bar" is measured by the mean velocity of the bar; setting every note to one value would remove all accents.
- The setting for the feel of the drums and later changes by the person are applied afterwards and may move single velocities.
