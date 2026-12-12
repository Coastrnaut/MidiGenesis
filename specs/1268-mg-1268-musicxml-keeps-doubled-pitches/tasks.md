---
description: "Tasks for MG-1268 MusicXML keeps doubled pitches"
---

# Tasks: MusicXML keeps doubled pitches

**Input**: Design documents from `specs/1268-mg-1268-musicxml-keeps-doubled-pitches/`

**Tests**: required (constitution V; spec SC-001..SC-003).

## Phase 1: Setup

- [ ] T001 Depend on MG-1267's voice layers in src/export/package.cpp (same branch; no new files)

## Phase 2: Foundational

- [ ] T002 Add the planted doublings to tests/core_standalone/musicxml_voices_check.cpp: two tracks on C4 at bar 1 beat 1 (two parts, one C4 each), one track with C4 twice at one onset (voices 1 and 2), one track with C4 three times (voices 1, 2, 3), a doubled pitch with two lengths (split by length only); count C4 notes read back and assert no `duplicate_pitch` item

## Phase 3: User Story 1 - Doubled notes stay in the score (P1)

**Goal**: the n-th copy of a pitch within a length class goes to the class's n-th layer (FR-001..FR-004).
**Independent test**: `ctest -R core.musicxml_voices`.

- [ ] T003 [US1] Split each length class into layers by copy order (track order) in the layer builder of `toMusicXml` (src/export/package.cpp); a class has as many layers as its most doubled pitch
- [ ] T004 [US1] Remove the `duplicate_pitch` item and its unsupported line from src/export/package.cpp and note it as no longer produced in include/midigenesis/export/package.h

## Phase 4: Polish

- [ ] T005 Update tests/core_standalone/r6_export_drop_report_check.cpp (planted list, planted kinds, AS7 missing-item case switched to another planted kind) and tests/scripts/r6_export_report_check.cpp (planted kinds); regenerate tests/fixtures/r6_export/planted.export_report.json (explicit version change)
- [ ] T006 Build Release through the build token and run `core.musicxml_voices`, `core.r6_export_drop_report`, `cli.r6_export_report`, `export.musicxml_xsd`

## Dependencies

MG-1267 T003/T004 -> T002 -> T003 -> T004 -> T005 -> T006.

## Implementation Strategy

US1 is the whole feature; lands in the same change as MG-1267's layer builder.
