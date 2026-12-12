# Feature Specification: MusicXML dynamics from note velocities

**Feature Branch**: `feat/mg-1266-1269-musicxml`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1266: MusicXML export writes dynamics marks derived from note velocities. AC-1: A song
with pp..ff velocities exports <dynamics> elements at the changes. [pass: planted velocity ramp / fail: drop report
only]. AC-2: Constant velocity exports one dynamics mark or none, per the documented rule. [pass: flat fixture / fail:
mark on every note]. Source PG-42; nearest MG-102, MG-648."

## Clarifications

### Session 2026-12-12

- Q: For a flat-velocity part, should the score carry one mark or none (AC-2 allows either)? → A: One mark at the part's first note, so every part states its level; then a mark only on a level change (reversible lead default, autonomous run).
- Q: Where is a mark placed relative to the staff and to a tempo mark at the same note? → A: Below the staff, written right before the first note of its onset and after any tempo mark that falls there.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Loud and soft passages show as dynamics in the score (Priority: P1)

A person exports a song to MusicXML. The song gets louder and softer through note velocities, but today the score has
no dynamics at all and the export report only says the velocities were dropped. After this feature the score carries
standard dynamics marks (ppp, pp, p, mp, mf, f, ff, fff) derived from the velocities: one mark where a part starts and
one wherever its loudness level changes, so a reader sees the shape of the music without a mark on every note.

**Why this priority**: it is the whole feature; dynamics are part of the music and a score without them misreads it.

**Independent Test**: export a planted velocity ramp and a flat-velocity song and read the dynamics back from the score;
`core.musicxml_dynamics`.

**Acceptance Scenarios**:

1. **Given** a track with notes whose velocities rise through the pp, p, mp, mf, f and ff levels (one level per bar),
   **When** the song is exported to MusicXML, **Then** the part has one dynamics mark per level change, in order pp, p,
   mp, mf, f, ff, each placed at the first note of the new level.
2. **Given** a track whose notes all have the same velocity, **When** it is exported, **Then** the part has exactly one
   dynamics mark, at its first note (documented rule: one mark at the start, then only on changes).
3. **Given** an onset whose notes have different velocities, **When** it is exported, **Then** its level is the level
   of its loudest note.
4. **Given** any exported song, **When** the export report is read, **Then** the `velocities` item per part says the
   velocities were changed (written as dynamics levels), not dropped.

### Edge Cases

- A note continued across a bar line (tie) gets no new mark.
- A level that returns to the previous one after a change is marked again (each change is marked).
- Velocity 0 or out-of-range values cannot occur in a valid song; the lowest level covers velocities 1..23.
- Extra voices (MG-1267/MG-1268) carry no marks of their own: the level of an onset covers all its notes.
- Every part gets marks, including percussion parts (MG-1269).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each note velocity MUST map to one of eight levels: ppp 1-23, pp 24-39, p 40-55, mp 56-71, mf 72-87,
  f 88-103, ff 104-119, fff 120-127.
- **FR-002**: The level of an onset MUST be the level of its loudest note.
- **FR-003**: Each part MUST get one dynamics mark at its first onset and one at every later onset whose level differs
  from the last mark written in that part; no other marks. A mark is placed below the staff, right before the first
  note of its onset (after any tempo mark written there).
- **FR-004**: Each mark MUST also carry the playback loudness of that onset's loudest velocity (as a percentage of the
  MusicXML default forte velocity 90, rounded), so playback follows the mark.
- **FR-005**: The export report's `velocities` item per part MUST change from `dropped` to `changed`, with a detail
  naming the number of notes and the number of marks written; the report schema and version stay unchanged.
- **FR-006**: The exported score MUST pass the structure check with no issues and validate against the MusicXML 4.0
  schema; the export stays offline and deterministic.

### Key Entities

- **Dynamics level**: one of the eight named loudness levels and its velocity band.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted ramp, the score holds exactly 6 dynamics marks, in the planted order, each at the planted
  change.
- **SC-002**: For the flat song, the score holds exactly 1 dynamics mark.
- **SC-003**: 0 structure-check issues; 100% of schema-tested scores valid.

## Assumptions

- Owner start: lead brief of 2026-12-12 (group MG-1225, MG-1266..1269).
- The eight equal-width bands follow the common MIDI velocity-to-dynamics convention (mf around 80, f around 96).
- Every exported score changes (each part gains at least one mark): this is an explicit version change of the score
  output; the bundle goldens and journey goldens that record score bytes or report counts are updated with it.
- Hairpins (crescendo/diminuendo wedges) are out of scope.
- Evidence: the CTest logs of `core.musicxml_dynamics`, `export.musicxml_xsd`, `core.r6_export_drop_report` and
  `cli.r6_export_report` from the batch gate prove SC-001..SC-003.
- No provider contact, no spend.
