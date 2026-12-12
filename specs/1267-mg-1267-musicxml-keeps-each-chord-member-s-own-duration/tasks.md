---
description: "Tasks for MG-1267 MusicXML keeps each chord member's own duration"
---

# Tasks: MusicXML keeps each chord member's own duration

**Input**: Design documents from `specs/1267-mg-1267-musicxml-keeps-each-chord-member-s-own-duration/`

**Tests**: required (constitution V; spec SC-001..SC-003).

## Phase 1: Setup

- [ ] T001 Register the new Qt-free check `core.musicxml_voices` (program `musicxml_voices_check`, runner mg_core_tests, PASS_REGULAR_EXPRESSION "musicxml_voices_check: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Write the failing check tests/core_standalone/musicxml_voices_check.cpp: planted half C4 + quarter E4 at bar 1 beat 1 (and a one-length song); read the score text back and assert voice/duration per note, no `chord_duration` item, no `<backup>` for the one-length song

## Phase 3: User Story 1 - Notes that start together keep their own lengths (P1)

**Goal**: each quantized length of an onset is its own voice (FR-001..FR-005, FR-008).
**Independent test**: `ctest -R core.musicxml_voices`.

- [ ] T003 [US1] Build voice layers per onset in `toMusicXml` (src/export/package.cpp): quantized own length per note, length classes longest first, layer k -> voice k+1; voice 1 = longest class with the existing clip at the next onset and `overlap_truncated` item; further layers cut to the clipped voice-1 length; articulation of the first note (track order) of each layer
- [ ] T004 [US1] Write further voices per measure in src/export/package.cpp: after voice 1, `<backup>` to the measure start, `<forward>` with `<voice>` over gaps, notes with `<voice>v</voice>`, ties across bar lines with per-voice carry state; nothing extra in measures where only voice 1 sounds
- [ ] T005 [US1] Remove the `chord_duration` item and its unsupported line from src/export/package.cpp (kind stays listed as no longer produced in the `ExportDrop` comment of include/midigenesis/export/package.h)
- [ ] T006 [US1] Add the three-length onset and the bar-crossing voice-2 tie cases to tests/core_standalone/musicxml_voices_check.cpp

## Phase 4: Polish

- [ ] T007 Update MG-648 checks for the removed kind: tests/core_standalone/r6_export_drop_report_check.cpp (planted list, planted kinds, the planted chord now notated in two voices) and tests/scripts/r6_export_report_check.cpp (planted kinds), and regenerate tests/fixtures/r6_export/planted.export_report.json with the checker's write mode (explicit version change)
- [ ] T008 Build Release through the build token and run `core.musicxml_voices`, `core.r6_export_drop_report`, `cli.r6_export_report`, `export.musicxml_xsd`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. MG-1268 extends T003; MG-1266 and MG-1269 build on T004.

## Implementation Strategy

MVP is US1 (the only story); land T003-T005 together, then the tests and goldens.
