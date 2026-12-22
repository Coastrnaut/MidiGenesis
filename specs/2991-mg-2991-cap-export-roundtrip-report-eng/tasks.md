---
description: "Task list for MG-2991 (export round-trip report)"
---

# Tasks: Export round-trip report (MG-2991)

**Input**: spec.md, plan.md, data-model.md, contracts/roundtrip-report.md. **Tests**: requested (backlog.cap_export_roundtrip_report.ac01).

## Phase 1: Foundational
- [X] T001 Declare RoundTripCheck (name `onsets` | `loudness_order` | `articulations`, carried, kept, differing >= 0, part, bar, detail), RoundTripFile and RoundTripReport (schema `midigenesis.roundtrip_report`, version 1) with toJson, and both roundTripReport overloads in include/midigenesis/export/roundtrip_report.h

## Phase 2: User Story 1 - one report (P1)
- [X] T002 [US1] Implement the score part (toMusicXml, readMusicXml, musicXmlLosses diagnostics, matching by part, pitch and nearest start within ppq/8) and the MIDI part (compositionToSmf V3 + writeSmf, readSmf + smfToComposition, tracks with notes in order, own loss list: note_missing, note_added, note_start, note_length, dynamics, articulation) in src/export/roundtrip_report.cpp
- [X] T003 [US1] Implement the three intent checks (onsets exact tick; loudness pairs across the eight MG-1266 levels keep strict direction; articulations equal; MIDI articulations carried false) in src/export/roundtrip_report.cpp
- [X] T004 [US1] Add BundleOptions::roundTripReport and write roundtrip_report.json from the written score and MIDI bytes in include/midigenesis/export/package.h and src/export/package.cpp
- [X] T005 [US1] Add `--roundtrip-report` to the export command (flag list and summary line) in src/cli/main.cpp

## Phase 3: User Story 2 - reject a broken export (P1)
- [X] T006 [US2] Write tests/core_standalone/mg2991_roundtrip_report_check.cpp ac1: planted song kept in both files with listed losses; score without attack attributes fails `onsets`; score without dynamics fails `loudness_order`; register backlog.cap_export_roundtrip_report.ac01 in tests/core/CMakeLists.txt

## Phase 4: User Story 3 - legato back (P2)
- [X] T007 [US3] Write "ord." at the first non-legato voice-1 onset after a legato run in src/export/package.cpp
- [X] T008 [US3] Read "legato"/"ord." words as the legato articulation of voice-1 notes in src/export/musicxml_import.cpp; ac1 asserts the read-back legato equals the song's

## Phase 5: Polish
- [X] T009 Reconfigure, build mg_core_tests midigenesis mg_musicxml_xsd, run `^(backlog\.cap_export_roundtrip_report\.|backlog\.r8_04[67]\.|export\.musicxml_xsd$|cli\.r6_export_report$|core\.musicxml_)`, compare MIDI hashes with the pre-change exports, name changed goldens
- [X] T010 Governance: interface index (new schema literal and CLI option), honesty reasons if needed, core-step dropped rows if needed

## Dependencies
T001 -> T002 -> T003 -> T004 -> T005; T006 after T003; T007 -> T008; T009, T010 last.

## Phase 6: Convergence

- [X] T011 Add a CLI test `cli.export_roundtrip_report` running `midigenesis export` with `--roundtrip-report` on the planted fixture, expecting the `round-trip:` summary line and the roundtrip_report.json file, in tests/cli/CMakeLists.txt per FR-008 (partial)
