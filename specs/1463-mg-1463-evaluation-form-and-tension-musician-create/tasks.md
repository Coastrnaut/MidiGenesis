# Tasks: MG-1463 final-chorus key lift

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/compose-request.md](contracts/compose-request.md)

## Phase 1: Setup

- [x] T001 Add `int finalChorusLift = 0;` with its comment ("semitones, -11..11; 0 = the exact existing route") to `ComposeRequest` in include/midigenesis/generators/song.h

## Phase 2: User Story 1 - Lift the last chorus (P1)

Goal: the final chorus and what follows it are lifted by the requested interval with one recorded key change.
Independent test: `core.arrangement.final_chorus_lift`.

- [x] T002 [US1] Validate the lift (`song.bad_lift` outside -11..11) at the start of composeSong in src/generators/song.cpp
- [x] T003 [US1] Find the final chorus (last section of type `chorus`; `song.no_final_chorus` when the lift is non-zero and none exists) in src/generators/song.cpp
- [x] T004 [US1] After groove and humanization, after assignChannels (before id allocation), raise pitched notes (role not Drums/Percussion, channel not 9) starting at or after the final chorus, octave-folded into 0..127, in src/generators/song.cpp
- [x] T005 [US1] Rebuild chords starting at or after the final chorus from their roman numeral in the lifted key; append one KeyChange at the final chorus's bar; add the report note, in src/generators/song.cpp
- [x] T006 [US1] Write tests/core_standalone/final_chorus_lift_check.cpp (song_key_lift, seed 11: lift 0 vs +2 comparisons, one key change, drums unchanged, chorus1/chorus2 chords unchanged, default identical across two runs, both errors)
- [x] T007 [US1] Register the program in tests/generators/CMakeLists.txt as `core.arrangement.final_chorus_lift` (mg_test_program in mg_core_tests, PASS_REGULAR_EXPRESSION "final_chorus_lift_check: OK", TIMEOUT 300)

## Phase 3: Polish

- [x] T008 Build `agent-ninja-release` through the build token and run `core.arrangement.final_chorus_lift` plus the generators tests (`ctest -R "arrangement|song|generators"`)

## Dependencies

T001 → T002..T005 → T006/T007 → T008. T006 and T007 can be written in parallel with T002..T005 (different files).

## Implementation strategy

Single story; MVP is the whole feature.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the Release build of feat/w1-g014-evaluation: every FR
and task is built and its tests pass (`ctest --tests-from-file`, 10/10 group tests passed). No remaining work appended.
