# Feature Specification: How a measurement moves through the sections

**Feature Branch**: `feat/b1000-studio-1`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1385: for two alternatives, the compare metrics panel shows a per-section trajectory of each chosen metric,
and any metric that cannot be measured for a section is shown as unmeasured with its reason, never as zero.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: How are the sections of two versions matched? → A: By name, first bar and length; a section that only one has is shown
  for both (Edge Cases).
- Q: Which measurements are shown before a choice? → A: The same up to three most changed ones for which the panel already
  lists findings (FR-004).
- Q: How many can be shown at once? → A: Eight; the panel says how many were left out (Edge Cases).
- Q: Is the drawing required? → A: The text table is the main form; a small drawing follows the focused measurement (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Follow a measurement through the song (Priority: P1)

A musician compares two alternatives. One number for the whole song hides where they differ, so the panel shows each
chosen measurement section by section for both.

**Why this priority**: an average over the song can be equal although the chorus of one version is much denser.

**Independent Test**: compare two alternatives that differ in one section only and see the difference in that section only.

**Acceptance Scenarios**:

1. **Given** a song with three sections and two alternatives, **When** the musician compares them, **Then** each chosen
   measurement has one line per alternative with one value for each of the three sections, in song order.
2. **Given** alternatives that differ in the second section only, **When** the lines are read, **Then** the values of the first
   and third section are equal and those of the second differ.
3. **Given** the list of measurements, **When** the musician chooses others, **Then** the section lines show those.

### User Story 2 - See what could not be measured (Priority: P1)

Where a section gives too little to measure, the musician reads "unmeasured" and the reason.

**Why this priority**: a zero would look like a real and very low value.

**Independent Test**: use a song with a silent section and read its cell.

**Acceptance Scenarios**:

1. **Given** a section without notes, **When** its values are shown, **Then** every cell of that section says "unmeasured"
   and that the section has no notes, and no cell shows 0.
2. **Given** a section with too few notes for one measurement, **When** it is shown, **Then** that cell says "unmeasured" with
   the measurement's own reason, while other measurements show their values.
3. **Given** a drawn line for a measurement, **When** a section is unmeasured, **Then** the line has a gap there.

### Edge Cases

- The song has no sections: the panel says so and shows no section lines.
- A section exists in one alternative only: the other shows "unmeasured" with "this version has no such section".
- A measurement compares sections with each other, so one section alone can't give a value: it is unmeasured with its reason.
- A measured value that really is 0 is shown as 0 and stays different from an unmeasured one.
- More measurements are chosen than fit: the first eight in list order are shown and the panel says how many were left out.
- A drawing would be empty (every entry unmeasured): the drawing says so in words.
- The comparison is refused: the section lines are emptied together with the table.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The compare metrics panel MUST show, for each chosen measurement and each compared version, one value for every
  section, in song order, with the section's name and bars.
- **FR-002**: A section's value MUST be measured from that section's music alone, not taken from or averaged over the song.
- **FR-003**: A value that can't be measured MUST be shown as "unmeasured" with its reason in words, and MUST NOT be shown or
  drawn as 0.
- **FR-004**: The musician MUST be able to choose the measurements in the panel's existing list. Before any choice, the
  measurements that changed most are shown.
- **FR-005**: The section lines MUST be readable by assistive technology as text and usable with the keyboard alone. A drawing
  MUST NOT be the only form, and MUST tell the versions apart by more than colour.
- **FR-006**: The section lines MUST use the same units and the same wording as the panel's list, and MUST NOT give a total,
  a rank or a judgement of quality.
- **FR-007**: Reading the section lines MUST NOT change the song or a stored candidate.

### Key Entities

- **Section line**: one measurement, one version, one entry for each section.
- **Entry**: a measured value with its unit, or "unmeasured" with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every chosen measurement the number of entries equals the number of sections, for both alternatives.
- **SC-002**: 0 unmeasured entries are shown or drawn as 0.
- **SC-003**: When two alternatives differ in one section, the entries of all other sections are equal.
- **SC-004**: Every unmeasured entry has a reason.

## Assumptions

- "Two alternatives" are the columns of the panel: two candidates, or a candidate and the version it started from.
- A note belongs to the section it starts in. A note that sounds past the end of its section counts up to that end.
- The values describe measurable properties of the notes only.

## Dependencies

The existing compare metrics panel and the existing registered measurements. Offline; no provider call.
