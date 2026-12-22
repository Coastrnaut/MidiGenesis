# Tasks: MG-2830 P001 D-minor F# share with its denominator and instruments

**Input**: Design documents from `specs/2830-mg-2830-additions-mg-1108-pcps/`
**Tests**: requested (SC-001..SC-005, cli.mg2830_p001_fsharp_joined).

## Phase 1: Setup

- [X] T001 Confirm the residual: the key report has no denominator or track breakdown and no test pins the P001 instruments (git grep "denominator\|pc_ticks" src/evolution tests/cli/studio/lab); record in specs/2830-mg-2830-additions-mg-1108-pcps/research.md R3

## Phase 2: Foundational

- [X] T002 In src/evolution/lab_commands.cpp keyReportJson, accumulate integer ticks per track and per pitch class in the existing loop, keeping `pc_histogram` computed exactly as before (double per class over the total, rounded to 6 decimals)

## Phase 3: User Story 1 - the share says what it is a share of (P1)

**Independent Test**: `cli.mg2830_p001_fsharp_joined` sum identities.

- [X] T003 [US1] Add `denominator` {`basis`: "note duration in ticks of the pitched tracks (drums and percussion excluded)", `total_ticks`: integer >= 0, `excluded_tracks`: names of role drums/percussion tracks in song order} after `tonic_agrees` in src/evolution/lab_commands.cpp
- [X] T004 [US1] Add `tracks` (one per pitched track in song order: `name`, `role` (role name), `program` 0..127, `ticks` integer >= 0, `pc_ticks` 12 integers) after `denominator` in src/evolution/lab_commands.cpp
- [X] T005 [P] [US1] Write tests/cli/studio/lab/mg2830_p001_fsharp_joined.cmake part 1: read P001 from docs/lab/engineering/protocol/prompts/tuning.json, run A1 and A2 with --key-report twice (byte-identical), check sum(tracks.ticks) == total_ticks, per-track sum(pc_ticks) == ticks, and pc_histogram[i] equal to the summed pc_ticks[i] / total_ticks within 5e-7 for all 12 classes

## Phase 4: User Story 2 - joined fixture and bound (P1)

**Independent Test**: same test, fixture part.

- [ ] T006 [US2] Produce tests/fixtures/lab/mg2830-p001-key-report.json from the built binary (prompt_id P001, seed 2026, per arm total_ticks and tracks name/role/program/ticks/fsharp_ticks) and review the values
- [ ] T007 [US2] Part 2 of the test script: compare every arm with the fixture exactly; F# share below 0.01 overall and on every pitched track with ticks > 0
- [X] T008 [US2] Register cli.mg2830_p001_fsharp_joined in tests/cli/CMakeLists.txt next to cli.r6_lab_arm_minor_mode (same WS/REPO/WORK inputs, PASS_REGULAR_EXPRESSION on the OK line, TIMEOUT 900)

## Phase 5: Polish

- [ ] T009 Planted faults (drum notes counted in the denominator; the last pitched track dropped from `tracks`): build each, record that the test fails, revert; write specs/2830-mg-2830-additions-mg-1108-pcps/evidence/planted-faults.md
- [ ] T010 Gate-core and honesty rows if required (tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json)
- [ ] T011 Build midigenesis_ws and run `ctest -R "^cli\.(mg2830_p001_fsharp_joined|r6_lab_arm_minor_mode|r6_lab_arm_key_report|r6_studio_lab_commands)$"`; record in specs/2830-mg-2830-additions-mg-1108-pcps/evidence/tests.md

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Parallel examples

T005 (script) beside T003/T004 (C++), different files.

## Implementation strategy

MVP = US1 report fields; then the fixture and bound.
