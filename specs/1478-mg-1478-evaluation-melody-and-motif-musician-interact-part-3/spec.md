# Feature Specification: a theme starts with its upbeat

**Feature**: MG-1478 | **Created**: 2026-12-13 | **Status**: Draft
**Source**: CAP-0151 AC-3

## Background

Many melodies start before the first strong beat ("Hap-py BIRTH-day"). A song plan can reserve such a pickup bar (`PICKUP 1/4` adds bar 0),
but themes always start at bar 1. The pickup stays silent unless each note is written by hand with PATCH.

## Clarifications

### Session 2026-12-13

The lead decided in advance that the documented default is taken where it can be changed later.

- Q: Where is the upbeat stated? → A: in the theme, with the word PICKUP and a length, the same word the plan uses for its pickup bar.
- Q: What happens when the first upbeat has no room? → A: it is left out, the downbeat stays on the bar line, and a warning says so.
- Q: Can a theme have both an upbeat and its own meter? → A: no, this is refused with a reason.
- Q: Does the warning also come when the theme only enters in a later section? → A: no; there the theme starts on its downbeat by rule, and the
  warning is only for a theme that starts in bar 1. It comes once per theme.
- Q: What if the plan's pickup is longer than the upbeat? → A: the upbeat sounds right before bar 1, the time before it stays silent.

## User Scenarios & Testing

### User Story 1 - The melody starts with its upbeat (Priority: P1)

**Why this priority**: this is the whole request.

**Independent Test**: a plan with a pickup of a quarter note and a theme whose first note is its upbeat, without any patch.

**Acceptance Scenarios**:

1. **Given** a plan in 4/4 with a pickup of 1/4 and the theme G4 | C5 E5 G5 with an upbeat of 1/4, **When** the song is made, **Then** G4
   sounds on beat 4 of bar 0 and C5 on beat 1 of bar 1.
2. **Given** this plan, **When** it is checked, **Then** the warning about a silent pickup does not appear.
3. **Given** a theme of exactly four bars including its upbeat, **When** it repeats, **Then** each repeat has its upbeat before its bar line.

### User Story 2 - The plan check says when the upbeat cannot sound (Priority: P2)

**Independent Test**: the same theme in a plan without a pickup.

**Acceptance Scenarios**:

1. **Given** a plan without a pickup, or with one shorter than the theme's upbeat, **When** the song is made, **Then** the theme starts with its
   downbeat on bar 1 and a warning says that the first upbeat is not heard.

### Edge Cases

- The theme enters later than bar 1: its first upbeat would fall into the section before, so it is left out; the downbeat is on the first bar of the
  section.
- The end of a section cuts the theme as before; an upbeat that falls into its last beats still sounds and leads into the next section.
- A track that develops its theme (DEVELOPMENT): the first statement is the plain theme, so the same rule holds.
- A track that plays the theme in bar 1 is muted there: nothing sounds in bar 0 either, and the warning about a silent pickup stays.
- The stated upbeat does not end at the end of a note, or is as long as the whole theme: the plan is refused with the reason.
- A theme with an upbeat and its own meter (METER): refused, because each rule places the bars in its own way.
- A theme made FROM another, and phrases: they have no upbeat unless the theme itself states one.

## Requirements

### Functional Requirements

- **FR-001**: A theme MUST be able to say how long its upbeat is; its first notes and rests up to this length are the upbeat.
- **FR-002**: Where a track starts with this theme in bar 1 and the plan's pickup is long enough, the upbeat MUST sound right before bar 1.
- **FR-003**: The note after the upbeat MUST be on beat 1 of the first bar of every section that starts with the theme.
- **FR-004**: The theme MUST repeat without a gap: the next upbeat follows the last note of the theme before.
- **FR-005**: The warning about a silent pickup MUST NOT appear when an upbeat sounds in bar 0; a warning MUST appear when a stated upbeat
  cannot sound at the start.
- **FR-006**: Plans without a stated upbeat MUST give the same notes and hash as before.
- **FR-007**: The text form and the JSON form of a plan MUST both carry the upbeat and keep it.

## Success Criteria

- **SC-001**: In the test plan the downbeat is on beat 1 of bar 1 and the upbeat ends there, to the tick.
- **SC-002**: All fixed hashes of older plans stay.

## Assumptions

- The upbeat belongs to the theme and not to the track, so that every track that plays the theme places it the same way.
