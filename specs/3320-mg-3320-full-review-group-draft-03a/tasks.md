# Tasks: MG-3320 Chord map and non-chord tones judged from the rendered notes

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-notes.md

## Phase 1: Foundational

- [ ] T001 Declare BarHarmony, NonChordTone, HarmonyMap, harmonyFromNotes() and harmonyMapJson() in include/midigenesis/analysis/harmony_notes.h

## Phase 2: User Story 1 - the heard chord map (P1)

- [ ] T002 [US1] Implement bar rows (soundingChord per bar; declared chord at the bar's first tick; agreement by root and pitch-class set; refuse over 1024 bars) in src/analysis/harmony_notes.cpp
- [ ] T003 [P] [US1] Test planted A minor declared as C (all bars differ), declared chords changed or removed (heard map identical), agreeing bar, drums-only and empty bars in tests/unit/test_harmony_notes.cpp

## Phase 3: User Story 2 - non-chord tones (P1)

- [ ] T004 [US2] Implement non-chord tones (pitched notes outside the heard chord of their start bar; track, index, bar, beat from 1, offset, pitch; ordered by start, track index, pitch) in src/analysis/harmony_notes.cpp
- [ ] T005 [US2] Test the planted B at lead bar 2 beat 3 is the only one, drums never listed, none in a bar without a heard chord, in tests/unit/test_harmony_notes.cpp

## Phase 4: User Story 3 - the studio command (P2)

- [ ] T006 [US3] Add `theory harmony-notes` (read only, schema mg.studio.harmony_notes/1, text form, catalog examples) in src/cli/studio/studio_harmony_notes.cpp, declared in src/cli/studio/studio_core.h and registered in src/cli/studio/studio_commands.cpp
- [ ] T007 [US3] Test JSON form keys and determinism (two calls byte-identical) through harmonyMapJson in tests/unit/test_harmony_notes.cpp

## Phase 5: Polish

- [ ] T008 Re-run `cmake --preset windows-msvc-ninja`, build mg_qt_tests, mg_core_tests, mg_repo_check and the studio hosts, run `^(test_harmony_notes|governance\.interface_index|governance\.r6_test_honesty)$` and the studio catalog tests
- [ ] T009 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (MODE=write, then MODE=check: 0 defects)

## Dependencies

T001 before all; T002 before T004; T006 after T004; tests after their code. MVP: US1.
