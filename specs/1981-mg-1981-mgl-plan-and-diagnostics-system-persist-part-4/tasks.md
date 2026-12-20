# Tasks: Plan instrument name follows a program change (MG-1981)

**Input**: Design documents from `specs/1981-mg-1981-mgl-plan-and-diagnostics-system-persist-part-4/`
**Tests**: requested by the ledger acceptance (test `mgl.instrument_name_follows_program`).

## Phase 1: Setup

- [X] T001 Register the test program `instrument_name_follows_program_check` and the CTest `mgl.instrument_name_follows_program` in tests/mgl/CMakeLists.txt

## Phase 2: User Story 1 - the plan names the new instrument (P1)

**Independent test**: acoustic_piano track, program 4 set by adjust_track: plan INSTRUMENT electric_piano, review source `plan`.

- [X] T002 [US1] In adjustTrack, after the program is set: when the plan track names an INSTRUMENT whose catalogue program differs from the new program, set it to `theory::instrumentForTrack(compiled role, program)`'s name when its source is Program, in src/mgl/transaction.cpp
- [X] T003 [P] [US1] Test: program 4 on an acoustic_piano track gives INSTRUMENT electric_piano and PROGRAM 4; `orch::resolveInstrument` gives instrument electric_piano with source `plan`; the plan diff lists `/tracks/<i>/instrument`; undo restores acoustic_piano; a transaction whose later op fails leaves acoustic_piano and program 0, in tests/mgl/instrument_name_follows_program_check.cpp

## Phase 3: User Story 2 - no stale name without a catalogue match (P1)

- [X] T004 [US2] When no catalogue instrument of the role has the new program, remove INSTRUMENT and write `roleName(role)` as ROLE when the track had none, in src/mgl/transaction.cpp
- [X] T005 [US2] Test: program 5 on an acoustic_piano track without ROLE: no INSTRUMENT, ROLE piano, recompiled role piano; edge cases: same program keeps the name, a track without INSTRUMENT gets none, in tests/mgl/instrument_name_follows_program_check.cpp

## Phase 4: Polish

- [X] T006 Note the rule in the transaction header comment (include/midigenesis/mgl/transaction.h, adjust_track)
- [X] T007 Build mg_core_tests and run `mgl.instrument_name_follows_program` plus the transaction and orchestrator tests (`mgl\.|orch|orchestrat`) through the test token

## Dependencies

T001 first; T002 → T003; T004 → T005; T007 last. T002 and T004 edit the same function (sequential).

## Implementation Strategy

US1 and US2 are one small function change; one test program covers both.
