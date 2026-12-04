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

## Follow-up: tempo and key changes, fidelity report (research paper/code mismatch item 10, claim C08)

Defect fix after the gated revision; spec.md and plan.md are left unchanged (stale-evidence rule).

- [x] T902 Write tempo changes after the start as `<direction>` with `<metronome>` and `<sound tempo>` in the measure where they fall (first part only, like the opening tempo), with `<offset sound="yes">` when the change falls inside a note or rest
- [x] T903 Write key changes as `<attributes><key>` in the measure where the key changes, in every part, and spell notes in the key in force (a tied note keeps the spelling of the bar where it started)
- [x] T904 List in the fidelity report (`MusicXmlReport::unsupported`) whatever is still not written: tempo/key changes after the last measure, tempi that are not whole BPM, notes of one onset with different lengths, duplicate pitches at one onset
- [x] T905 The bundle returns the report (`BundleResult::musicXmlUnsupported`), writes it and the structure check to quality_report.json (`musicxmlUnsupported`, `musicxmlStructureIssues`); `midigenesis export` prints one `musicxml_not_exported:` line per item and the studio status bar names the count
- [x] T906 Scores without tempo/key changes keep their exact output (pinned SHA-256 in tests/core_standalone/musicxml_fidelity_check.cpp); the MCP XSD test exports a fourth plan with tempo changes, and `export.musicxml_xsd` (MSXML and .NET) exports the fixture tests/fixtures/musicxml/tempo_key_changes.mgproj (tempo change inside a bar, key change to E flat major) and checks its `<sound tempo>`, `<offset>` and later `<key>`
- [x] T907 Evidence: .autonomy/evidence/MG-102/fix-item10-red.log and fix-item10-green.log
