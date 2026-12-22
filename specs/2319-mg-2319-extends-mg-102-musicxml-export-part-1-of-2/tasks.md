---
description: "Task list for MG-2319 (MusicXML export, part 1 of 2)"
---

# Tasks: MusicXML export, part 1 of 2 (MG-2319)

**Input**: Design documents from `specs/2319-mg-2319-extends-mg-102-musicxml-export-part-1-of-2/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/interchange-and-reimport.md, quickstart.md

**Tests**: requested by the ledger (backlog.r8_046.ac01..ac05, each with a planted fault).

## Phase 1: Setup

- [X] T001 Create the check program skeleton with one subcommand per AC (ac1..ac5) in tests/core_standalone/mg2319_musicxml_part1_check.cpp and register backlog.r8_046.ac01..ac05 (PASS_REGULAR_EXPRESSION "mg2319_musicxml_part1_check acN: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Record the pre-change sha256 of tests/fixtures/r6_export/planted.export_report.json and of the bundle MIDI files of the planted song in RESUME.md (for the golden and byte-stability report)

## Phase 3: User Story 1 - Interchange check level (P1)

**Goal**: export_report.json names the check level. **Independent test**: backlog.r8_046.ac01.

- [X] T003 [US1] Add the Interchange struct ("level" one of `none`, `structure`, `read_back`; structure run/issues; read_back run/ok/notes/kept/losses/error; schema "not checked by the product") to ExportDropReport and the optional `const Composition* song = nullptr` parameter of makeExportDropReport in include/midigenesis/export/package.h
- [X] T004 [US1] Compute the interchange block in makeExportDropReport and write "interchange" after "musicxmlStructure" in ExportDropReport::toJson; pass the heard song from exportBundle in src/export/package.cpp
- [X] T005 [US1] Write ac1 in tests/core_standalone/mg2319_musicxml_part1_check.cpp: level read_back with counts for a bundle with a score; level none without a score; level structure for a score with a planted structure issue
- [X] T006 [US1] Regenerate tests/fixtures/r6_export/planted.export_report.json with `--write-golden` and add a version note in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - Performed onsets kept (P1)

**Goal**: off-grid onsets keep their performed offset. **Independent test**: backlog.r8_046.ac02.

- [X] T007 [US2] Keep the per-pitch performed offset in each Layer and write `attack="N"` (N != 0, ticks, performed minus written) on the first written piece of each note; extend the microtiming detail with "; performed onsets kept as note attack offsets" in src/export/package.cpp
- [X] T008 [US2] Apply the `attack` attribute to the start of the note it begins in src/export/musicxml_import.cpp
- [X] T009 [US2] Write ac2: a take with +7, -5 and on-grid onsets (one tied across a bar, one at tick 0 pulled late) is written with the offsets and read back at the performed ticks; an on-grid song's score holds no attack

## Phase 5: User Story 3 - Legato expression text (P2)

**Goal**: legato written as text. **Independent test**: backlog.r8_046.ac03.

- [X] T010 [US3] Write the words direction "legato" before the first voice-1 onset of each legato run and remove the legato drop and unsupported text in src/export/package.cpp
- [X] T011 [US3] Write ac3: two legato runs give two "legato" texts at their first notes; no legato item in the report; a song without legato has no words

## Phase 6: User Story 4 - Score reimport (P2)

**Goal**: an edited score becomes the next version. **Independent test**: backlog.r8_046.ac04.

- [X] T012 [US4] Add LegacyFormat::MusicXml (name "musicxml", not offered by legacyFormatFromName/legacyFormatForPath) and its readLegacy case (readMusicXml; not-read findings to dropped `musicxml.<kind>`, notation findings to warnings) in include/midigenesis/workspace/legacy_import.h and src/workspace/legacy_import.cpp
- [X] T013 [US4] Choose the score path by exporter::isScorePath in reimportMidi, compare with the current version's own score read back, reason "import musicxml <file>", set MidiReimport::kind in include/midigenesis/workspace/midi_reimport.h and src/workspace/midi_reimport.cpp
- [X] T014 [US4] Print the kind in the `ws reimport` text line in src/cli_ws/ws_cli.cpp
- [X] T015 [US4] Write ac4: workspace with a song; its own score reimported is refused unchanged; an edited score (one note moved) becomes version #2 by import with the reason; version #1 unchanged; a locked song refuses; a malformed score refuses with ws.import.read

## Phase 7: User Story 5 - Proof of existing behaviour (P3)

- [X] T016 [US5] Write ac5: one planted song with drums, a tempo change in bar 2, a key change at bar 3, a doubled pitch and a chord of two lengths; the score holds unpitched notes in a percussion part, the later tempo, the later key and the second voice with per-member lengths

## Phase 8: Polish

- [X] T017 Add the planted attack/legato song to the schema check in tests/cmake/musicxml_xsd_test.cmake (needles `attack="` and `<words>legato</words>`)
- [X] T018 Build mg_core_tests, midigenesis, midigenesis_ws and mg_musicxml_xsd through the token; run the quickstart regex; show one planted fault per test; record results in RESUME.md
- [X] T019 Confirm the bundle MIDI hashes of T002 are unchanged and list every changed golden with old and new sha256

## Dependencies

- T001 before every test task; T003 before T004; T007 before T008/T009; T012 before T013/T014/T015.
- US1..US5 are independent of each other except the shared files package.cpp (US1, US2, US3: sequential).

## Parallel examples

- T012..T014 (workspace files) can run beside T007..T010 (export files).

## Implementation strategy

MVP: US1 and US2. Then US3, US4, US5, then polish.
