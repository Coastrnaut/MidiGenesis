# Feature Specification: MG-3042 Dynamics shown per part, from velocity and controllers

**Feature Branch**: `feat/spec-ahead-5` (spec folder `specs/3042-mg-3042-cap-evaluation-metrics-dynamics-metric-eng`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3042, capability evaluation-metrics, dynamics metric. AC-1: a swell is not marked absent when controller data carries it. AC-2: an accent change is measured on the same instrument only. AC-3: within-role and cross-role levels are shown apart. Each needs a planted run the test must reject.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which controllers count as carrying dynamics? → A: Volume (controller 7) and expression (controller 11) on the part's own events; the readings are their values per bar (the last value in force at the end of each bar from the part's first note to its last), one series per controller.
- Q: What is a "steady" rise or fall? → A: Consecutive readings that never move against the direction; equal neighbours are allowed; the run counts when its first and last readings differ by at least 16 and it spans at least 3 readings.
- Q: Which bars give a part's velocity readings? → A: Each bar (bar of the onset) with at least one note of the part; its reading is the mean velocity of those notes; bars without notes break the run.
- Q: How is a role's level computed? → A: The mean velocity of all notes of the role's parts (note-weighted); a spread is the highest level minus the lowest.
- Q: When is the report shown? → A: In the normal analysis output (not with `--all`), only when the song has at least one part with notes; drum and percussion parts are included.

## Background

Today the song-wide dynamics numbers read note velocities only: the bar-to-bar dynamic range takes the mean velocity of all pitched notes in each bar, and accent consistency pools the notes of every part. A part whose swell is written as volume or expression controller moves (with flat note velocities) looks as if it had no swell, and a loud drum hit next to a soft piano note can read as an accent. Those two song-wide metrics are read by the CHART, so their meaning stays as it is; a changed meaning would be a new metric version with a registry row, which needs a research or owner ruling. This feature adds a separate, read-only dynamics report next to the song analysis that shows, per part and per role, where swells come from, the accent steps within each part, and the levels within and across roles. Numbers only; no judgement and no score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A swell carried by controllers is shown (Priority: P1)

A person reads the dynamics report of a song whose strings swell by expression controller moves while every note has the same velocity, and sees a swell on the strings part, carried by the controller.

**Why this priority**: AC-1; the case the song-wide range misses.

**Independent Test**: a planted part with flat velocity 80 and expression controller values rising 40, 60, 80, 100 over four bars.

**Acceptance Scenarios**:

1. **Given** the planted strings part, **When** the report is read, **Then** the part shows a swell carried by "controller".
2. **Given** a part whose note velocities rise bar by bar (60, 75, 90, 105) with no controller, **When** read, **Then** it shows a swell carried by "velocity".
3. **Given** a part with flat velocity and no controller moves, **When** read, **Then** it shows no swell.
4. **Given** a part whose velocities rise 60, 75, 90, 105 and whose expression rises 40, 60, 80, 100 over the same four bars, **When** read, **Then** it shows a swell carried by "both".

---

### User Story 2 - Accent steps within one part (Priority: P2)

A person sees, for each part, how many notes are clearly louder than the note before them in that same part, so a loud drum next to a soft piano never counts as a piano accent.

**Why this priority**: AC-2.

**Independent Test**: a piano part at a steady velocity 60 and a drum part at 110 whose hits fall between the piano notes.

**Acceptance Scenarios**:

1. **Given** that song, **When** the report is read, **Then** the piano shows 0 accent steps and the drums show 0 accent steps.
2. **Given** a piano part alternating 60 and 90, **When** read, **Then** each 90 after a 60 counts as one accent step in the piano.

---

### User Story 3 - Levels within a role and across roles shown apart (Priority: P3)

A person sees, for each role with two or more parts, the spread of levels between its parts, and separately the level of each role and the spread between roles.

**Why this priority**: AC-3.

**Independent Test**: two guitar parts with 8 notes each at velocity 70 and 90, and one bass part with 8 notes at 100.

**Acceptance Scenarios**:

1. **Given** that song, **When** the report is read, **Then** the guitar role shows a within-role spread of 20, and the cross-role list shows guitar 80 and bass 100 with a cross-role spread of 20, in two separate parts of the report.
2. **Given** a role with one part, **When** read, **Then** it has no within-role spread entry; a song with one role shows that role in the cross-role list with a cross-role spread of 0.

---

### Edge Cases

- A part with no notes: left out of the report and named as left out.
- Drum and percussion parts: their velocities count for accents and levels; swells are read on them too.
- Controller swell and velocity swell on the same part: "both".
- Controllers that apply to no note (after the bar of the last note): ignored. A part with no volume or expression events has no controller readings.
- Songs of every kind the analysis reads (project, MGL or MIDI file) are covered; nothing is written back.
- The full analysis listing (`--all`) is unchanged and does not show the report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The normal analysis output MUST gain a dynamics report when the song has a part with notes; it is not shown with the full listing (`--all`); the song-wide metric values, the full listing, the CHART, ranges and stored scores do not change.
- **FR-002**: For each part with notes, the report MUST say whether it has a swell and what carries it: "velocity" (a velocity run only), "controller" (a controller run only), "both" (one of each) or "none".
- **FR-003**: A velocity swell MUST be read from the part's per-bar mean velocity; a controller swell from the part's volume (7) or expression (11) controller value in force at the end of each bar; either needs a run of at least 3 consecutive readings that never moves against its direction and whose first and last readings differ by at least 16 steps (of 127). Bars without notes break a velocity run.
- **FR-004**: For each part, the report MUST count accent steps over the part's onsets in time order (notes starting together count as one onset at the velocity of the loudest): an onset is a step when it is at least 12 velocity steps louder than the previous onset of the same part; notes of other parts never take part.
- **FR-005**: The report MUST show within-role levels (for each role with two or more parts: each part's mean velocity and the spread between them) and cross-role levels (each role's note-weighted mean velocity, in the score model's role order, and the spread between roles) as two separate parts; a spread is the highest level minus the lowest.
- **FR-006**: The feature's test MUST reject three planted wrong reports, each one edit of the real report: the strings swell of User Story 1 set to "none"; the piano's accent steps of User Story 2 replaced by the count over the piano and drum onsets taken together in time order; the within-role list removed and its parts listed among the cross-role entries.

### Key Entities

- **Part dynamics**: part name, role, notes, swell carrier, accent steps, mean velocity.
- **Role levels**: within-role entries (role, parts with mean velocity, spread) and cross-role entries (role, mean velocity) plus the cross-role spread.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted parts of User Story 1, the swell carrier is right for 4 of 4 (controller, velocity, none, both).
- **SC-002**: Accent steps are right on both planted piano parts (0 and the alternating count).
- **SC-003**: Within-role spread 20 and cross-role spread 20 are shown in separate parts on the planted song.
- **SC-004**: Each planted wrong report of FR-006 is rejected: 3 of 3.
- **SC-005**: The full listing and the song-wide metric values of the existing analysis tests are byte-identical.

## Assumptions

- Thresholds 16 and 12 (of 127) are reading thresholds for this report only; no metric uses them.
- A combined loudness from velocity and controllers, and any change to expressive.dynamic_range or expressive.accent_consistency, need a research or owner ruling and are not planned here.
- GUI display goes to the studio window slot as a split (MG-3042-gui).
