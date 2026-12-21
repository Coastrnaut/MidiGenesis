# Tasks: MG-3334 Located MIDI differences, score drops and overlap losses

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/smf-located.md

## Phase 1: Foundational

- [ ] T001 Declare NoteEvent, ExportRisk, noteEvents(), noteEventsJson(), exportRisks(), exportRisksJson() in include/midigenesis/midi/smf_located.h

## Phase 2: User Story 1 - located differences (P1)

- [ ] T002 [US1] Implement noteEvents (B scaled to A's PPQ; group by track, channel, onset, pitch; exact matches removed; length then velocity pairs; lost and added; bar and beat from A's metre map, 4/4 default) in src/midi/smf_located.cpp
- [ ] T003 [US1] Add --events to `smf diff` (flag, `events` array for --what notes only, studio.usage.events otherwise, schema field) in src/cli/studio/studio_music_inputs.cpp
- [ ] T004 [P] [US1] Test four planted differences, identical files, 3/4 metre, different PPQ, repeated notes in tests/unit/test_smf_located.cpp

## Phase 3: User Story 2 - export risks (P1)

- [ ] T005 [US2] Implement exportRisks from compositionToSmf(V3) report (overlap shortened or moved, key approximated, tuning gap; bars and beats from the song's time map) in src/midi/smf_located.cpp
- [ ] T006 [US2] Add read-only `smf risks` (mg.smf.risks/1, text, catalog example) in src/cli/studio/studio_smf_risks.cpp, declared in src/cli/studio/studio_core.h, registered in src/cli/studio/studio_commands.cpp
- [ ] T007 [US2] Test the planted overlap (one entry, count equals the export report's rewrites), a song without overlap, a key the signature cannot hold in tests/unit/test_smf_located.cpp

## Phase 4: User Story 3 - score drops (P2)

- [ ] T008 [US3] Test that a score's not-read findings carry kind, part and bar in their JSON (scoreFindingsJson) in tests/unit/test_smf_located.cpp; cite core.musicxml_import_foreign and cli.score_check

## Phase 5: Polish

- [ ] T009 Reconfigure, build mg_qt_tests and the studio hosts, run `^(test_smf_located|core\.musicxml_import_foreign|cli\.score_check|governance\.interface_index)$` and the cli smf and catalog tests
- [ ] T010 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (MODE=write, MODE=check 0 defects)

## Dependencies

T001 first; T002 before T003; T005 before T006. MVP: US1.
