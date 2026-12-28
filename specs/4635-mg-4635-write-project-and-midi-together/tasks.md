# Tasks: Commands write the project and its MIDI together, the project first

**Input**: `specs/4635-mg-4635-write-project-and-midi-together/` (spec, plan, research, data-model, contracts/write-order.md, quickstart)

**Tests**: requested (FR-008). **Rule**: no build or test before the lead names a slot; a box is ticked only from a named log
under `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4635/`. MG-4870 is on this branch (merged from its branch or from main) before T001.

## Phase 1: Setup

- [ ] T001 Merge MG-4870 (feat/mg-4868-4870-files-true, or main once it has joined) in one commit; build `midigenesis` and `mg_core_tests` through the build token (`-j 5`); log `mg-4635/build-base.log`
- [ ] T002 Record the base's bytes and stdout of a successful run of each of the six commands into the test's fixture (AC-3); log `mg-4635/base-run.log`

## Phase 2: Foundational

- [ ] T003 In src/core/output_files.cpp: `MG_TEST_STOP_AFTER_RENAMES=N` (a whole number) ends the program with `std::_Exit(86)` after N renames; unset or not a whole number does nothing
- [ ] T004 Write tests/cli/write_order.cmake (`cli.write_order_mg4635`, registered in tests/cli/CMakeLists.txt with `-DMG=$<TARGET_FILE:midigenesis>`): helpers to make old outputs, run a command with the stop setting, list the folder (no temporary file), compare files by hash

## Phase 3: User Story 1 - a stop leaves files that can be made whole (P1) 🎯 MVP

- [ ] T005 [US1] Cases for stop 0 and stop 1 (and stop 2 for patch and fill) per data-model.md ("generate: project, MIDI; mgl compile: project, MIDI; mgl patch, mgl fill: project, plan, both kept as backup when replaced; song create: song.mgl, song.mid; export --routing: MIDI files, routing file"), and a second run making the pair whole (US1 AS1-AS4); run red on the base, log `mg-4635/red-today.log`
- [ ] T006 [US1] src/cli/main.cpp: generate's output set project then MIDI; export --routing's set MIDI files then the routing file
- [ ] T007 [US1] src/cli/mgl_cli.cpp: compile project then MIDI; patch and fill through `writePair` with the plan's keepBackup on when it replaces a file; `refusePairNames` asks `outputClash` for the plan's backup name; tests/cli/mgl_pair_together.cmake:118 gains song.mgl.bak with a comment naming MG-4635 FR-002
- [ ] T008 [US1] src/cli/studio/studio_song.cpp: song.mgl then song.mid through `writeFilesTogether`
- [ ] T009 [US1] Plants 01 (MIDI first), 02 (the first file renamed before the second is written), 04 (the plan without a backup), 06 (routing first): each red on its case, green after revert; logs `mg-4635/plant-0N-red.log`, `plant-0N-green.log`

## Phase 4: User Story 2 - a refused write leaves nothing new (P1)

- [ ] T010 [US2] Cases: an unwritable second path for each command (refused naming it, nothing new); `song create --out-dir D` with D/song.mgl present, no --overwrite, refused before the first request (no request line in the run's log, no spend booked); song create --resume with an existing song.mid (US2 AS1-AS3, Clarifications)
- [ ] T011 [US2] src/cli/studio/studio_song.cpp: the "exists without --overwrite" and "inside the project" checks of both outputs before the first request, beside `keepInputs` (:401 at 4fd72c77b9)
- [ ] T012 [US2] Plants 03 (only the first target checked) and 05 (song create's check after the request): red, then green; logs `mg-4635/plant-03-*.log`, `plant-05-*.log`

## Phase 5: User Story 3 - output unchanged (P1)

- [ ] T013 [US3] Case: each command's successful run equals T002's bytes and stdout (AC-3)

## Phase 6: Polish

- [ ] T014 Run `cli.mgl_pair_together`, the CLI suite of the touched area and `ctest --preset agent-ninja-product` through the test token; logs `mg-4635/targeted.log`, `mg-4635/product.log`
- [ ] T015 Run /speckit-converge through the Skill tool (no new person-visible text; say so in converge.md)
- [ ] T016 Renew the generated lists (tests/test-audit.tsv) in a separate last commit; log `mg-4635/lists.log`

## Dependencies

T001 → T002 → T003 → T004 → T005 (red) → T006-T008 → T009 → US2 (T010 red → T011 → T012) → T013 → T014-T016.

## Parallel opportunities

T006, T007 and T008 touch different files.

## Implementation strategy

MVP: US1 with its plants; US2's checks join in the same part (the naive order-only build fails AC-2).
