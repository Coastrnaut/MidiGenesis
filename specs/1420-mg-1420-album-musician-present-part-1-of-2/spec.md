# Feature Specification: Boundary cadence labels and the punch join view

**Feature Branch**: `feat/w1-g027-album` (spec folder `specs/1420-mg-1420-album-musician-present-part-1-of-2`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1420 (album, musician: present, part 1 of 2; source CAP-0117). AC-1: Section boundary analysis marks each
section end as closing (authentic or half cadence) or open, with fewer boundaries left unknown than today on the fixture
set; selecting a boundary shows its cadence type and jumps to the bar. Test `core.analysis.boundary_cadence_labels`
[fail: Boundaries are left unknown, or the cadence type shown is not the one at the selected bar.] AC-2: After a punch
edit, the join view shows the neighbour pitches and the leap on each side of both joins; an empty scope is reported as
undefined, not as 0. Test `gui.punch_join.boundary_leap` [fail: The leap is shown as 0 for an empty scope, or only one
side is shown.]

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04), recorded as a lead-reviewable
decision.

- Q: What is "today" for the unknown count? → A: The seam report's cadence at boundary (MG-756 seam cadence
  at boundary, empty when unknown), read on the same songs (SC-001).
- Q: What is "the fixture set"? → A: A constructed set of five songs in the test (plain cadences with a V of V half cadence in the home key, a modulation with a
  V of V half cadence, a section held on one chord, a minor-key song and a song without sections), named in the test
  file; no external corpus.
- Q: What is a punch edit and its scope? → A: A replacement of the notes of one track inside a time range [begin, end)
  (the scope); the join view reads that track and that range after the edit. The two joins are the scope's start (in
  join) and end (out join).
- Q: Which pitch is a neighbour when chords sound? → A: The top (highest) pitch at the neighbouring onset: outside the
  in join, the last onset before begin; inside, the first onset at or after begin; inside the out join, the last onset
  before end; outside, the first onset at or after end.
- Q: Are the two views docked in the studio window now? → A: No. They are studio panels that the window can host; docking
  goes through the panel catalogue (IA catalogue, help, levels) and is left to a follow-up so no generated catalogue
  changes here. Selecting a boundary emits the bar to jump to, which the window connects to its go-to-bar command.
- Q: How are the two views used without a mouse and with a screen reader? → A: Every list and text has an accessible
  name, the boundary list is selectable with the arrow keys, and the join view is plain text (FR-007).

## User Scenarios & Testing *(mandatory)*

The user is a musician shaping a song's form, and the reviewer reading the form analysis.

### User Story 1 - Each section end is closing, open or unknown (Priority: P1)

The musician wants to see, for every section boundary, whether the section before it closes (an authentic or half
cadence) or stays open, and which cadence it is, so that form decisions are made on what the music does. Today many
boundaries read unknown (a half cadence approached by its own dominant after a modulation, for example).

**Independent Test**: the five-song fixture set read by the boundary labels and by today's seam cadence.

**Acceptance Scenarios**:

1. **Given** a song with sections ending PAC, HC (in a new key, approached by V of V) and PC, **When** its boundaries are
   labelled, **Then** they read closing (PAC), closing (HC) and open (PC), with bar numbers of each boundary.
2. **Given** the fixture set, **When** the unknown counts are compared, **Then** the boundary labels leave fewer
   boundaries unknown than today's seam cadence.
3. **Given** a planted reading that leaves every boundary unknown, **When** it is checked, **Then** the test rejects it.

### User Story 2 - Selecting a boundary shows it and jumps to it (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the boundary panel on the song above, **When** the second boundary is selected, **Then** the detail shows
   "closing", "HC" and its key, and the panel asks the window to go to that boundary's bar.

### User Story 3 - The punch join view (Priority: P2)

After a punch edit the musician checks how the new notes meet the old ones at both ends.

**Acceptance Scenarios**:

1. **Given** a track with notes before, inside and after a scope, **When** the scope is punched (its notes replaced),
   **Then** the join view shows for the in join the outside and inside neighbour pitches and the leap, and the same for
   the out join.
2. **Given** a scope with no notes after the edit, **When** the view is read, **Then** both leaps read "undefined (empty
   scope)", never 0.
3. **Given** a scope at the start of the song (nothing before it), **Then** the in join's leap reads "undefined (no
   neighbour)" and the out join is still shown.

### Edge Cases

- A song with no sections has no boundaries (empty list, not an error).
- The last section's end (song end) is listed as a section end too (closing or open), marked as the song end.
- A punch scope with begin >= end is refused (no view).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The boundary labels MUST list every section end in order with its section label, the bar of the boundary
  (1-based, the bar after the section's last bar), the cadence subtype and key from the MG-1985 section-end reading,
  and a label: `closing` (PAC, IAC, HC), `open` (DC, PC, none) or `unknown` with its reason.
- **FR-002**: The report MUST state, for the same song, today's unknown count (seam cadence at boundary empty) and the
  new unknown count, over the boundaries both readings share (every section start after the first).
- **FR-003**: The boundary panel MUST list the boundaries; selecting one MUST show its label, subtype, key and bar and
  ask the window to go to its bar.
- **FR-004**: The punch join reading MUST give, for a track and a scope [begin, end), the in join and the out join, each
  with the outside neighbour pitch, the inside neighbour pitch and the leap (inside minus outside for the in join,
  outside minus inside for the out join), or `undefined` with a reason (`empty_scope`, `no_neighbour`) - never 0 for a
  missing side.
- **FR-005**: The punch join view MUST show both joins and both sides of each, and re-read them when the song changes.
- **FR-006**: The core readings MUST be Qt-free, deterministic and offline; the views only display them.
- **FR-007**: Both views MUST carry accessible names and be usable by keyboard (arrow keys select a boundary).

### Key Entities

- **Boundary label**: index, section label, boundary bar, song end (bool), subtype, key, label, reason.
- **Join**: side (in, out), outside pitch, inside pitch, leap or undefined with reason.

## Success Criteria *(mandatory)*

- **SC-001**: On the fixture set the boundary labels leave strictly fewer boundaries unknown than today's seam cadence.
- **SC-002**: The cadence type shown for a selected boundary is the one the reading gives at that boundary (1 of 1 in
  the test), and the bar asked for is that boundary's bar.
- **SC-003**: An empty scope shows "undefined" for both leaps (0 shown as a leap fails the test); both joins and both
  sides are shown.

## Assumptions

- The cadence rules and key in force are MG-1985's; this feature only labels and presents them.
- The punch edit itself is any edit through the document (the test replaces the scope's notes); this feature adds no
  new edit command.
