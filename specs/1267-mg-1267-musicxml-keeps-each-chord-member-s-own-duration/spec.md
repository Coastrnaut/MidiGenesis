# Feature Specification: MusicXML keeps each chord member's own duration

**Feature Branch**: `feat/mg-1266-1269-musicxml`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1267: MusicXML export keeps each chord member's own duration (voices) instead of
notating the onset group at its longest length. AC-1: A chord with a half and a quarter note exports two voices with
their own durations and no chord_duration drop. [pass: planted chord / fail: longest-length notation]. Source PG-43;
nearest MG-648, MG-102."

## Clarifications

### Session 2026-12-12

- Q: What does "byte-identical to before" compare against, given that MG-1266 (same group) adds dynamics marks to every score? → A: The note and voice content: a score without mixed-length onsets has no voice above 1 and no backup or forward move, and its notes are the notes written before this feature; the dynamics directions of MG-1266 are the only other difference (reversible lead default, autonomous run).
- Q: Is there a limit on the number of voices per part? → A: No limit; one voice per distinct length (and per doubling, MG-1268) at an onset, numbered from 1 (reversible lead default).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Notes that start together keep their own lengths in the score (Priority: P1)

A person exports a song to MusicXML (`score.musicxml` in the package, or `studio export --format musicxml`) and opens it
in a notation program. A track has notes that start together but end at different times, for example a held half note
under a quarter note. Today the score notates the whole group at the longest length, so the quarter note reads as a half
note, and the export report lists a `chord_duration` change. After this feature each length is kept: the notes of the
longest length stay in the part's first voice exactly as before, and each shorter length is written in its own further
voice of the same part, so the score shows both lengths and the export report no longer lists a `chord_duration` item.

**Why this priority**: it is the whole feature; wrong note lengths in the score are a silent musical error for anyone
reading or printing the export.

**Independent Test**: export a planted song with one onset holding a half note and a quarter note and read the score
back; `core.musicxml_voices`.

**Acceptance Scenarios**:

1. **Given** a track with a half note (C4) and a quarter note (E4) starting together on beat 1, **When** the song is
   exported to MusicXML, **Then** the part holds C4 as a half note in voice 1 and E4 as a quarter note in voice 2 of the
   same measure, and the export report has no `chord_duration` item.
2. **Given** a song in which every onset's notes share one length, **When** it is exported, **Then** the score has no
   voice above 1 and no `<backup>` or `<forward>`, and its notes equal the notes written before this feature.
3. **Given** a voice-2 note that is held across a bar line, **When** it is exported, **Then** it is tied across the bar
   in voice 2 with its full length.
4. **Given** a chord with three different lengths at one onset, **When** it is exported, **Then** it is written in three
   voices (longest in voice 1, then each shorter length in its own voice, longer before shorter).

### Edge Cases

- A shorter note that would still sound when the next onset of the track starts is clipped at that onset, as voice 1
  already is (the existing `overlap_truncated` rule and report item stay unchanged).
- Lengths are compared after the existing quantization to 1/32 notes; two notes whose quantized lengths are equal stay
  one chord in one voice.
- A measure in which an extra voice has no note gets no entry for that voice (the voice is written only in measures
  where it sounds); gaps inside a measure are skipped with forward moves, not written as rests.
- The score's structure check (the `musicxmlStructure` block of the export report) and the MusicXML 4.0 schema validation keep passing with the
  extra voices.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The MusicXML export MUST notate each note of an onset group at its own quantized length. Notes of the
  longest length at an onset form voice 1 (the existing notation); each shorter length forms one further voice,
  numbered 2, 3, ... from longer to shorter.
- **FR-002**: Every further voice of a measure MUST be written after voice 1 of that measure, preceded by a move back to
  the start of the measure, with forward moves over its silent spans and ties for notes crossing a bar line.
- **FR-003**: A further-voice note MUST be notated with its own quantized length, cut to the voice-1 length of its
  onset after voice 1's existing clip at the next onset (so it is cut only when voice 1 is cut); no new report kind is
  added for it.
- **FR-004**: The export report MUST no longer list a `chord_duration` item for any note (the length is kept). The
  report's schema and version stay unchanged; the kind name stays documented as no longer produced.
- **FR-005**: A song with no onset of mixed lengths MUST export the same notes in voice 1 only, with no `<backup>` or
  `<forward>`, as before this feature (the dynamics marks of MG-1266 are the only other change).
- **FR-006**: The exported score MUST pass the MusicXML structure check with no issues and validate against the MusicXML
  4.0 schema where the schema test runs.
- **FR-008**: The notes of each voice at an onset MUST carry the articulation of the first note (in track order) of
  that voice's layer; a tied continuation in the next measure carries none (as voice 1 today).
- **FR-007**: The export MUST stay offline, deterministic (same song, same bytes) and free of Qt in the core.

### Key Entities

- **Voice layer**: the notes of one onset that share one quantized length; layer k of an onset is written in voice k of
  its part.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted half-plus-quarter chord, 2 of 2 notes are read back from the score with their own
  lengths (half, quarter) and 0 `chord_duration` items are reported.
- **SC-002**: For songs without mixed-length onsets, 100% of exported scores have only voice 1 and 0 backup or forward
  moves.
- **SC-003**: 0 structure-check issues on every exported score of the feature's tests.

## Assumptions

- Owner start: the group was started by the lead brief of 2026-12-12 (feature group MG-1225, MG-1266..1269).
- The existing quantization (1/32 notes) and clipping rules of the MusicXML exporter (MG-102, MG-648) are kept; this
  feature changes only how mixed lengths at one onset are notated.
- MG-648's `chord_duration` kind was a report of this loss; once the loss is gone the item disappears. MG-648's spec is
  not edited; its tests are updated with this feature.
- MG-1268 (doubled pitches) uses the same voice layers; MG-1266 and MG-1269 build on the same writer.
- No provider contact, no spend, no new file format.
- Evidence: the CTest logs of `core.musicxml_voices`, `core.r6_export_drop_report`, `cli.r6_export_report` and
  `export.musicxml_xsd` from the batch gate prove SC-001..SC-003.
