# Feature Specification: MusicXML keeps doubled pitches

**Feature Branch**: `feat/mg-1266-1269-musicxml`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1268: MusicXML export keeps doubled pitches (two parts or voices) instead of dropping
the second note. AC-1: Two tracks doubling C4 export both notes. [pass: planted doubling / fail: duplicate dropped].
Source PG-44; nearest MG-648."

## Clarifications

### Session 2026-12-12

- Q: Should the one-track case count, given that AC-1 names two tracks (already two parts)? → A: Yes. AC-1 is checked as written (two tracks give two parts, both notes kept) and the one-track doubling, where the drop happened, is covered by the same voice layering (reversible lead default, autonomous run).
- Q: What does "byte-identical" compare against, given MG-1266 adds dynamics marks to every score in this group? → A: A score without doublings has the same notes in voice 1 only and no backup or forward move; the dynamics marks of MG-1266 are the only other difference.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A doubled note is written twice, not merged (Priority: P1)

A person exports a song to MusicXML. The song doubles a pitch: two tracks both play C4 at the same time, or one track
holds two notes of the same pitch starting together (for example a layered pad or a unison line written into one
track). Today two tracks are already two parts, but inside one track the second note of the same pitch at one onset is
merged into the first and the export report lists a `duplicate_pitch` drop. After this feature every doubled note is
written: two tracks give two parts that both hold the note, and inside one track the repeated note goes to a further
voice of the same part, so nothing is merged and no `duplicate_pitch` item is reported.

**Why this priority**: it is the whole feature; a merged note silently changes the note count of the score.

**Independent Test**: export planted doublings (two tracks on C4; one track with C4 twice at one onset) and count the
C4 notes read back from the score; `core.musicxml_voices`.

**Acceptance Scenarios**:

1. **Given** two pitched tracks that both play C4 on beat 1 of bar 1, **When** the song is exported to MusicXML,
   **Then** the score has two parts and each part holds that C4 (2 C4 notes in the score) and no `duplicate_pitch` item
   is reported.
2. **Given** one track with two C4 notes of the same length starting together, **When** it is exported, **Then** the
   part holds C4 in voice 1 and C4 in voice 2 at that onset (2 C4 notes) and no `duplicate_pitch` item is reported.
3. **Given** one track with C4 three times at one onset, **When** it is exported, **Then** the three notes are written
   in voices 1, 2 and 3.
4. **Given** a song without doubled pitches, **When** it is exported, **Then** the score has only voice 1 and no
   backup or forward move, with the notes written before this feature.

### Edge Cases

- A doubled pitch whose two notes have different lengths is already split by length (MG-1267); no further voice is
  needed for it.
- A doubled pitch is detected after the existing onset quantization to 1/32 notes, so two notes a few ticks apart that
  quantize to one onset count as a doubling.
- The full MIDI file of the package is unchanged by this feature (its same-pitch overlap fix of MG-648 stays as it is).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every note of a pitched track MUST appear in the exported score; the export MUST NOT merge two notes of
  the same pitch at one onset.
- **FR-002**: Within one onset and one length, the first note of each pitch (in track order) MUST stay in that length's
  first voice; the n-th copy of a pitch MUST go to that length's n-th voice, numbered after the voices of longer lengths
  (the voice layering of MG-1267).
- **FR-003**: Doubled pitches on two different tracks MUST stay as one note in each track's part.
- **FR-004**: The export report MUST no longer list a `duplicate_pitch` item; schema and version unchanged.
- **FR-005**: A song without doubled pitches (and without mixed lengths at one onset) MUST export its notes in voice 1
  only, with no backup or forward move, as before this feature (the dynamics marks of MG-1266 are the only other change).
- **FR-006**: The exported score MUST pass the structure check with no issues and validate against the MusicXML 4.0
  schema where the schema test runs; the export stays offline and deterministic.

### Key Entities

- **Doubling**: two or more notes of one track with the same pitch at one quantized onset.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each planted doubling, the number of C4 notes read back from the score equals the number planted
  (2 of 2 across two tracks; 2 of 2 and 3 of 3 inside one track).
- **SC-002**: 0 `duplicate_pitch` items are reported for any of the planted songs.
- **SC-003**: Songs without doublings: 100% of scores with voice 1 only; 0 structure-check issues.

## Assumptions

- Owner start: lead brief of 2026-12-12 (group MG-1225, MG-1266..1269).
- AC-1 names two tracks; two tracks were already two parts, so this feature also covers the one-track case named in
  the scope ("two parts or voices"), which is where the drop happened.
- Shares the voice layering of MG-1267; the MG-648 spec is not edited, its tests are updated.
- No provider contact, no spend.
- Evidence: the CTest logs of `core.musicxml_voices`, `core.r6_export_drop_report` and `cli.r6_export_report` from the
  batch gate prove SC-001..SC-003.
