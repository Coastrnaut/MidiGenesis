# Feature Specification: MusicXML percussion part for drum tracks

**Feature Branch**: `feat/mg-1266-1269-musicxml`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1269: MusicXML export writes a percussion part for drum and percussion tracks. AC-1:
A drum track exports an unpitched percussion part that validates against the MusicXML 4.0 XSD. [pass: planted
kick/snare track / fail: percussion_track drop]. Source PG-45; nearest MG-648, MG-102."

## Clarifications

### Session 2026-12-12

- Q: Which tracks count as drum or percussion tracks? → A: The tracks with the drums or percussion role, the same tracks the exporter skipped before (a pitched-role track on MIDI channel 10 stays a pitched part); reversible lead default, autonomous run.
- Q: What does "byte-identical" compare against, given MG-1266 adds dynamics marks to every score in this group? → A: A song without drum or percussion tracks keeps its parts, part ids and notes exactly; the dynamics marks of MG-1266 are the only other difference.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Drum tracks appear in the score as a percussion staff (Priority: P1)

A person exports a song with a drum track to MusicXML and opens it in a notation program. Today the drum and
percussion tracks are left out of the score and the export report lists a `percussion_track` drop for each. After this
feature each drum or percussion track becomes its own part on a percussion staff: every hit is an unpitched note placed
on the usual drum-staff line for that instrument (kick low, snare in the middle, cymbals on top with x note heads), and
the part names its instruments with their General MIDI drum sounds so a notation program plays them back on the drum
channel.

**Why this priority**: drums are part of nearly every generated song; a score without them is incomplete for anyone
who prints or edits it.

**Independent Test**: export a planted kick/snare track and read the score: a percussion part with unpitched kick and
snare notes, no `percussion_track` item; the schema validation test covers generated songs with drums;
`core.musicxml_percussion`, `export.musicxml_xsd`.

**Acceptance Scenarios**:

1. **Given** a song with a pitched track and a drum track holding kick (MIDI 36) on beats 1 and 3 and snare (MIDI 38)
   on beats 2 and 4, **When** it is exported to MusicXML, **Then** the score has two parts, the drum part has a
   percussion clef and four unpitched notes (two kick, two snare) each linked to its instrument, and the export report
   has no `percussion_track` item.
2. **Given** generated songs with drums, **When** they are exported, **Then** every score validates against the
   MusicXML 4.0 schema.
3. **Given** a drum hit on a sound without a known staff place (for example MIDI 81, open triangle), **When** it is
   exported, **Then** it is still written, on a documented default staff place, and named "Drum 81" if it has no General
   MIDI name in the table.
4. **Given** a song without drum or percussion tracks, **When** it is exported, **Then** its parts, part ids and notes
   equal those written before this feature (only the dynamics marks of MG-1266 are added).

### Edge Cases

- A drum-only song exports a score with only percussion parts (before: a score with no part).
- Drum hits of different lengths or doubled sounds at one onset use the voice layering of MG-1267/MG-1268.
- An empty drum track (no notes) gets no part, as for pitched tracks.
- Part numbers follow track order, so a song whose drum track came before a pitched track renumbers the later parts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every drum or percussion track with notes MUST be exported as one part in track order, with a percussion
  clef and no key signature.
- **FR-002**: Each distinct MIDI drum sound of the track MUST be one instrument of the part, named by its General MIDI
  percussion name (or "Drum N"), played on the track's MIDI channel with that sound's MIDI key.
- **FR-003**: Each hit MUST be an unpitched note on its instrument's staff place, linked to that instrument, with this
  staff place and note head per MIDI key: 35, 36 kick F4; 37 side stick C5 x; 38, 40 snare C5; 39 clap C5 x; 41, 43 floor
  tom A4; 45, 47 low/mid tom D5; 48, 50 high tom E5; 42 closed hi-hat G5 x; 44 pedal hi-hat D4 x; 46 open hi-hat G5
  circle-x; 49, 57 crash A5 x; 52 china A5 x; 55 splash A5 x; 51, 59 ride F5 x; 53 ride bell F5 diamond; every other key
  E4 with a normal head.
- **FR-004**: The export report MUST no longer list a `percussion_track` item; schema and version unchanged.
- **FR-005**: The exported scores MUST pass the structure check with no issues and validate against the MusicXML 4.0
  schema; songs without drum tracks keep their parts, part ids and notes unchanged; the export stays offline and
  deterministic.

### Key Entities

- **Percussion instrument**: one MIDI drum sound of a track, with its name, MIDI key and staff place.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted kick/snare track, 4 of 4 hits are read back as unpitched notes linked to the right
  instrument, and 0 `percussion_track` items are reported.
- **SC-002**: 100% of exported scores in the schema test validate against the MusicXML 4.0 schema.
- **SC-003**: Songs without drum tracks: 100% of scores keep their part list and notes unchanged.

## Assumptions

- Owner start: lead brief of 2026-12-12 (group MG-1225, MG-1266..1269).
- Staff places follow the common drum-set notation (FR-003); any other sound sits on E4 (documented default).
- Evidence: the CTest logs of `core.musicxml_percussion`, `export.musicxml_xsd` and `core.r6_export_drop_report` from
  the batch gate prove SC-001..SC-003.
- MG-648's spec is not edited; its tests (drum-only song) are updated with this feature.
- No provider contact, no spend.
