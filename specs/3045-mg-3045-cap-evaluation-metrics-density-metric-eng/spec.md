# Feature Specification: MG-3045 Density shows both how many notes and how long they sound

**Feature Branch**: `feat/spec-ahead-5` (spec folder `specs/3045-mg-3045-cap-evaluation-metrics-density-metric-eng`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3045, capability evaluation-metrics, density metric. AC-1: note count and sounding duration both reported; a planted run where only one is reported must be rejected.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Is sounding duration the sum of note lengths or the time in which some note sounds? → A: The time in which at least one note sounds (overlaps counted once); the sum is not reported.
- Q: Where does the report appear? → A: In the normal `analyze` output as `density`, like the playing report; not with `--all`, and not in the metrics batch table.
- Q: Which unit is time given in? → A: Beats (quarter notes), with the share of the song or section length beside it; seconds are not reported.
- Q: Are part entries also split by section? → A: No; parts are given over the whole song and sections over all parts, which is enough to tell a few long notes from many short ones.
- Q: How are numbers rounded? → A: To 4 decimals in the output; the test compares to 1e-4.

### Session 2026-12-24

Lead ruling (research R161, groups 15-20; reversible, recorded by the group 15 builder).

- Q: Do the song's end and its bar count follow one rule? → A: Yes, one rule: the bar count is the song's own bar count (the end of the last section; without sections the bar holding the last note's end, a note ending on a bar line opening no bar), and the song's end is the start of the bar after the last counted bar; a note starting at or after that end is not counted, and every length and share is cut at it. No second end (such as the last note's end tick) is used.

## Background

The song's density metrics (rhythm.density_consistency, arrangement.density_balance, arrangement.section_contrast and texture.density_arc) count note starts only, so two held pad notes and sixty-four short hi-hat notes over the same eight bars are told apart only by count, and a part that sounds all the time can read as sparse. Those metrics are read by the CHART, so their meaning stays as it is; a changed meaning would be a new metric version with a registry row, which needs a research or owner ruling. This feature adds a separate, read-only density report next to the song analysis that gives, for each part and for each section, both the number of notes and the time in which notes sound. The existing playing report already gives a sounding share, but for pitched parts only, with no note rate and no sections, and it stays as it is. Numbers only; no judgement and no score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A few long notes and many short ones are told apart (Priority: P1)

A person reads the density report of an 8-bar song in 4/4 with a pad part of two notes each held four bars and a hi-hat part of sixty-four notes each a quarter of a beat long, and sees for each part both its note count and its sounding time.

**Why this priority**: it is the whole ask.

**Independent Test**: the planted 8-bar song above.

**Acceptance Scenarios**:

1. **Given** the planted song, **When** the report is read, **Then** the pad shows 2 notes, 0.25 notes per bar, 32 beats sounding and a sounding share of 1.0, and the hi-hat shows 64 notes, 8 notes per bar, 16 beats sounding and a share of 0.5.
2. **Given** the same song with two sections of 4 bars each, **When** read, **Then** each section shows 33 notes (1 pad note and 32 hi-hat notes), 8.25 notes per bar, 16 beats sounding (some part sounds throughout) and a share of 1.0.
3. **Given** a part holding a three-note chord for one bar, **When** read, **Then** it shows 3 notes and 4 beats sounding (time in which notes overlap counted once).
4. **Given** a part with no notes, **When** read, **Then** it shows 0 notes, 0 notes per bar, 0 beats and a share of 0.

---

### Edge Cases

- Notes of length zero count as notes and add no sounding time.
- A note running past the song's end counts once and sounds only up to the end; a note starting at or after the end is not counted.
- A song with no sections has an empty section list; the part entries are still given.
- A note crossing a section boundary counts in the section where it starts and sounds in each section for the time it overlaps it.
- Tempo changes do not change the numbers (time is in beats); metre changes are read through the song's bar lengths.
- Drum and percussion parts follow the same rules; muted parts are read like the song-wide metrics read them (counted).
- Songs of every kind the analysis reads (project, MGL or MIDI file) are covered; nothing is written back.
- The full analysis listing (`--all`) is unchanged and does not show the report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The normal analysis output MUST gain a density report (named `density`) when the song has at least one part (none for a song without parts); its about text says it is not one of the song's density metrics; it is not shown with the full listing; the song-wide metric values, the CHART, ranges and stored scores do not change.
- **FR-002**: For each part, in score order, the report MUST give its note count (notes starting before the song's end), notes per bar (note count / the song's bar count), its sounding time in beats (the length of the time, up to the song's end, in which at least one of its notes of length above zero sounds) and its sounding share (sounding time / the song's length in beats).
- **FR-003**: For each section, in the order stored in the song (overlapping sections each count their own range; bars in no section belong to none), the report MUST give the same four values over all parts: notes starting in the section, notes per bar of the section, sounding time within the section (time in which any note of any part sounds) and its share of the section's length.
- **FR-004**: The song's bar count and length MUST be those of the song analysis, by the one rule of Clarification 2026-12-24 (the bar count ends with its last section, or, when it has no sections, with the bar holding its last note's end, a note ending on a bar line opening no bar; the song ends where the bar after the last counted bar starts); time is in beats (quarter notes); values are rounded to 4 decimals and the test compares them to within 0.0001.
- **FR-005**: The feature's test MUST reject two planted wrong reports made from the real report of User Story 1 scenario 2: the sounding time and share removed from the hi-hat's entry (only the count reported), and the note count and notes per bar removed from the first section's entry (only the time reported).

### Key Entities

- **Part density**: part name, role, note count, notes per bar, sounding beats, sounding share.
- **Section density**: section name, bars, note count, notes per bar, sounding beats, sounding share.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the four planted cases of User Story 1, every value is right: 4 of 4 cases.
- **SC-002**: Both planted wrong reports of FR-005 are rejected.
- **SC-003**: The full listing and the song-wide metric values of the existing analysis tests are byte-identical.

## Assumptions

- "Sounding duration" is read as the time in which at least one note sounds (overlaps counted once), not the sum of note lengths; the sum would make a held chord read as longer than the bar.
- Time is given in beats, not seconds, so tempo edits do not change density.
- Any change to the density metrics named in Background, or a new density metric, needs a research or owner ruling and is not planned here.
- GUI display goes to the studio window slot as a split (MG-3045-gui).
