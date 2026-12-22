# Tasks: MG-3384 Tempo keeps its beat unit

**Input**: spec.md, plan.md, data-model.md, contracts/plan-tempo-beat.md

## Phase 1: Setup

- [ ] T001 Add CTest rows backlog.mg3384.ac01_dotted_quarter_elapsed and backlog.mg3384.ac02_export_reimport_elapsed (program tempo_beat_elapsed_check, PASS "tempo_beat_elapsed_check: OK", TIMEOUT 300) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `struct TempoBeat { double quartersPerBeat; double perMinute; std::string written; }` and `std::optional<TempoBeat> tempoBeat` to SongPlan in include/midigenesis/ai/ai.h ("quartersPerBeat > 0, not 1"; "perMinute > 0"; "written non-empty")

## Phase 3: User Story 2 - The plan keeps the beat unit (P1)

- [ ] T003 [US2] planFromConstraints sets tempoBeat when c.tempoResolution.stated and quartersPerBeat != 1 (perMinute = c.tempo / quartersPerBeat, written = matched) in src/ai/ai.cpp
- [ ] T004 [US2] planToJson writes "tempo_beat" only when set; planFromJson reads it when present and refuses `plan.tempo_beat` on bad shape or when |clamp(perMinute x quartersPerBeat, 40, 200) - tempo| > 0.01 in src/ai/ai.cpp
- [ ] T005 [US2] Check: plan of "a jig in 6/8, dotted quarter = 72" records 1.5 / 72 / "dotted quarter = 72"; JSON round trip; "120 bpm" and tempo-free prompts have no field; a stored plan without it loads; a disagreeing field is refused, in tests/core_standalone/tempo_beat_elapsed_check.cpp

## Phase 4: User Story 1 - Elapsed time in song and preview (P1)

- [ ] T006 [US1] Check: composed song, three bars = 5.000 s ±1 ms from the tempo map and from scheduleComposition; planted 72-quarter song (7.5 s) rejected, in tests/core_standalone/tempo_beat_elapsed_check.cpp

## Phase 5: User Story 3 - Export and re-import (P1)

- [ ] T007 [US3] Check: compositionToSmf -> writeSmf -> readSmf -> smfToComposition keeps bar lines 2-4 within one tick and 1 ms; planted re-import with a 72-quarter tempo rejected, in tests/core_standalone/tempo_beat_elapsed_check.cpp

## Phase 6: Polish

- [ ] T008 Document the field beside tempo_end in the ai.h SongPlan comment and contracts/plan-tempo-beat.md; build mg_core_tests and run `^(backlog\.mg3384\.|core\.brief\.tempo_beat_unit$)`

## Dependencies

T001, T002 first; T003-T004 before T005-T007; T008 last. US1 and US3 only need T002-T003.

## Phase 7: Replay unchanged (lead brief rule)

- [ ] T009 Set tempoBeat only for a new brief (ConstraintSet::newBrief) in src/ai/ai.cpp; check that the jig replayed as a stored brief has no "tempo_beat" in tests/core_standalone/tempo_beat_elapsed_check.cpp
