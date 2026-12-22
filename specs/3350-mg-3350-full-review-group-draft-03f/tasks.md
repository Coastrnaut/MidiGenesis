# Tasks: MG-3350 Each edit turn is judged on the property it requested

## Phase 1: Setup

- [X] T001 Add CTest rows backlog.mg3350.ac01_pitch_request_met, .ac02_tempo_only_met, .ac03_other_notes_not_met (edit_turn_check <case>) in tests/core/CMakeLists.txt; reconfigure for the new globbed source

## Phase 2: Foundational

- [X] T002 Declare TurnProperty, TurnRequest ("fromBar, toBar 1-based inclusive; direction +1 up/louder, -1 down/softer; value BPM or bar count"), TurnStatus, TurnResult, turnStatus and editLoopStatus in include/midigenesis/analysis/edit_turn.h
- [X] T003 Note-tuple comparison (notes changed, changed region bars or 0) in src/analysis/edit_turn.cpp

## Phase 3: US1 - Pitch (P1)

- [X] T004 [US1] Pitch and dynamics: mean over the role's notes starting in the bars; unknown when the part is missing or has no notes there, in src/analysis/edit_turn.cpp
- [X] T005 [US1] Check: bass raised in bars 5-8 met with evidence and notes changed yes; identical notes not met, notes changed no, region none; planted "notes changed = met" reporter rejected, in tests/core_standalone/edit_turn_check.cpp

## Phase 4: US2 - Tempo (P1)

- [X] T006 [US2] Tempo: tempo at the requested bar equals the value within 0.01 BPM, evidence with the value before, in src/analysis/edit_turn.cpp
- [X] T007 [US2] Check: tempo 100 -> 120 from bar 9 with identical notes met, notes changed no, region none; planted "no progress when notes are identical" rejected, in tests/core_standalone/edit_turn_check.cpp

## Phase 5: US3 + US4 - Other notes, loop, unknown (P1/P2)

- [X] T008 [US3] Check: raise-bass request where only drums changed: not met, notes changed yes, region the drum bars, in tests/core_standalone/edit_turn_check.cpp
- [X] T009 [US4] Structure and timing (unknown "timing is not measured"); editLoopStatus one result per turn; check a three-turn loop, in src/analysis/edit_turn.cpp and tests/core_standalone/edit_turn_check.cpp

## Phase 6: Polish

- [X] T010 Build mg_core_tests and run `^backlog\.mg3350\.`

## Dependencies

T001-T003 first; T004 before T005; T006 before T007; T008-T009 after T003; T010 last.
