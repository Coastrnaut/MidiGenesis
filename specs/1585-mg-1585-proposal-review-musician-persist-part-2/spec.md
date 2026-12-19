# Feature Specification: Arrangement templates keep the tempo map of placed sections (MG-1585)

**Feature Branch**: `feat/w1-g029-proposal-review`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-1585 (CAP-0211 part 2, proposal review, actor musician, artifact arrangement template apply
(tempo)). AC-2: applying a template that copies an outro keeps the ritardando on the copied outro and leaves the original
section's tempo map untouched (fail: the copied outro plays at the base tempo, or the original loses its ramp).

## Clarifications

### Session 2026-12-18

- Q: Which tempo does a placed section start at? → A: The tempo in force at the start of its source section in the
  original song; the tempo changes inside the source section follow at the same offsets in every repeat that reaches
  them, and the tempo is set back at the next placed section's start (lead default, reversible).
- Q: What happens to tempo changes in material outside every song section? → A: They are not placed, like the notes
  there; the existing "outside every song section" notice covers them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A copied outro keeps its ritardando (Priority: P1)

A musician applies an arrangement template (MG-442) to a song whose outro slows down. The alternative arrangement places
the outro's material in the template's outro (and anywhere else the template asks for it); the slowing goes with the
material instead of being dropped, and the original song is not changed.

**Why this priority**: today every tempo change after the start is dropped, so a ritardando outro plays at the base tempo
in the alternative.

**Independent Test**: a 4/4 song at 100 BPM with sections intro, verse, outro, the outro holding tempo points 90, 80, 70
in its last bar; applying a template whose outro is placed elsewhere gives an alternative whose tempo at the placed
outro's matching ticks is 90, 80, 70, whose other sections play at 100, and the original song's tempo map is unchanged.

**Acceptance Scenarios**:

1. **Given** a song whose outro slows from 100 to 70 BPM, **When** a template with an outro is applied, **Then** the
   alternative's tempo map holds the same slowing at the same offsets inside the placed outro, and the section after it
   (if any) starts at its own source tempo.
2. **Given** the same application, **When** the original song is read afterwards, **Then** its tempo map equals the map
   before the application.
3. **Given** a source section shorter than its template section (repeated), **When** placed, **Then** each repeat holds
   the source's tempo changes at the same offsets, and a change that falls after the template section's end is not
   placed.
4. **Given** a song with no tempo change after the start, **When** a template is applied, **Then** the result's tempo map
   is the single starting tempo, as before.

### Edge Cases

- A tempo change exactly at a source section's start is the placed section's starting tempo.
- A tempo change exactly at a source section's end belongs to the next section (its starting tempo), not to the
  section that ends there.
- Two placements whose tempos are equal at a boundary leave no duplicate tempo point.
- The "later tempo change(s) dropped" notice no longer appears; a notice states how many tempo changes were carried.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each placed section MUST start at the tempo in force at its source section's start in the original song.
- **FR-002**: Tempo changes strictly inside a source section MUST be placed at the same offset in every repeat of that
  source within the template section, and not beyond the template section's end.
- **FR-003**: The original song (its tempo map and everything else) MUST stay unchanged.
- **FR-004**: Songs with a single tempo MUST give the same alternative as before (no new tempo points).
- **FR-005**: The notices MUST state the number of tempo changes carried instead of the dropped-tempo notice, as
  "N tempo change(s) carried with their sections", and only when N is at least 1.

### Key Entities

- **Tempo point**: tick and microseconds per quarter note in the song's time map.

## Success Criteria *(mandatory)*

- **SC-001**: For the fixture, the placed outro's tempo at each carried point equals the source value (3 of 3), and the
  rest of the alternative plays at 100 BPM.
- **SC-002**: The original song's tempo map is equal before and after (count and every point).
- **SC-003**: A single-tempo song's alternative has exactly 1 tempo point.

## Assumptions

- The template engine keeps the song's own meter (MG-442); bars are of equal length, so offsets are tick offsets.
- Meter changes inside a source are out of scope (the engine keeps one meter).
