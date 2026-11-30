# Tasks: MG-102 MusicXML export

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-102/`.

- [x] T001 Write tests in tests/unit/test_export.cpp (red recorded in .autonomy/evidence/MG-097/red-phase-build.log)
- [x] T002 Implement toMusicXml and checkMusicXmlStructure
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.

## Schema validation (owner approval 2026-11-30)

- [x] T900 Vendor the official MusicXML 4.0 XSD (W3C tag v4.0, FSA) under tests/fixtures/musicxml/xsd-4.0 with source URLs and SHA-256
- [x] T901 Add `scripts/validate_musicxml.ps1` (MSXML 6, offline) and CTest `export.musicxml_xsd` validating exports from four presets plus a rejected negative control
