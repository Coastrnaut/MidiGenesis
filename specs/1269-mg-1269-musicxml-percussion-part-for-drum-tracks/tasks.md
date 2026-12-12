---
description: "Tasks for MG-1269 MusicXML percussion part for drum tracks"
---

# Tasks: MusicXML percussion part for drum tracks

**Input**: Design documents from `specs/1269-mg-1269-musicxml-percussion-part-for-drum-tracks/`

**Tests**: required (constitution V; spec SC-001..SC-003).

## Phase 1: Setup

- [ ] T001 Register the Qt-free check `core.musicxml_percussion` (program `musicxml_percussion_check`, runner mg_core_tests, PASS_REGULAR_EXPRESSION "musicxml_percussion_check: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Write tests/core_standalone/musicxml_percussion_check.cpp: AS1 planted song (one pitched track, one drum track with kick 36 on beats 1 and 3, snare 38 on 2 and 4): two parts, percussion clef and no `<key>` in the drum part, 4 unpitched notes (2 kick on F4, 2 snare on C5) each with an `<instrument id>` declared in its score-part, no `percussion_track` item; AS3 case: MIDI 81 written on E4 and named "Drum 81", closed hi-hat 42 with an x head; drum track before a pitched track renumbers parts in track order; drum-only song gives a score with one percussion part

## Phase 3: User Story 1 - Drum tracks appear as a percussion part (P1)

**Goal**: drums/percussion role tracks become unpitched percussion parts (FR-001..FR-006).
**Independent test**: `ctest -R core.musicxml_percussion`.

- [ ] T003 [US1] Add the drum staff table to src/export/package.cpp exactly as spec FR-003 (35/36 kick F4; 37 side stick C5 x; 38/40 snare C5; 39 clap C5 x; 41/43 A4; 45/47 D5; 48/50 E5; 42 G5 x; 44 D4 x; 46 G5 circle-x; 49/52/55/57 A5 x; 51/59 F5 x; 53 F5 diamond; every other key E4 normal) with General MIDI names, "Drum k" otherwise
- [ ] T004 [US1] Stop skipping percussion tracks in `toMusicXml` (src/export/package.cpp): per drum part write score-instrument and midi-instrument (midi-channel ch+1, midi-program prog+1, midi-unpitched key+1) entries per distinct key, attributes with percussion clef and no key or key changes, notes as `<unpitched>` with display-step/display-octave, `<instrument id>` after ties, `<notehead>` after dot when not normal
- [ ] T005 [US1] Remove the `percussion_track` item and its unsupported line from src/export/package.cpp and note it as no longer produced in include/midigenesis/export/package.h

## Phase 4: Polish

- [ ] T006 Require at least one validated `<unpitched>` note in tests/cmake/musicxml_xsd_test.cmake (a preset with drums) so the schema check covers the percussion part
- [ ] T007 Update tests/core_standalone/r6_export_drop_report_check.cpp (drum-only case: no percussion_track items, a percussion part), tests/scripts/r6_export_report_check.cpp, tests/journeys/journeys.cmake and tests/journeys/r6/goldens/cli.txt (`counts.percussion_track` field), and regenerate tests/fixtures/r6_export/planted.export_report.json (explicit version change)
- [ ] T008 Build Release through the build token and run `core.musicxml_percussion`, `export.musicxml_xsd`, `core.r6_export_drop_report`, `cli.r6_export_report`, the journeys cli test

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006/T007 -> T008. Drum notes use the MG-1267 voice layers (simultaneous hits of different lengths), so T004 follows MG-1267 T004.

## Implementation Strategy

US1 is the whole feature; T006 and T007 can run in parallel once T005 lands.
