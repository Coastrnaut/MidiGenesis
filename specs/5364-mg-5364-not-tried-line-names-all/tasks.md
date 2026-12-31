# Tasks: The not-tried line names every grammar item (MG-5364)

**Input**: `specs/5364-mg-5364-not-tried-line-names-all/`

**Tests**: written and committed before the code.

A box is ticked only from a build or test log that proves it.

## Phase 1: Setup

None: the branch and the test programs exist.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - The line leaves no setting out (P1)

**Goal**: 32 names. **Independent test**: core.value_ranges_register_nottried.

- [x] T001 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290 Passed) tests/core_standalone/value_ranges_register_check.cpp: read the settings from the page's rules, name nine of them that the reader must find, and compare
- [x] T002 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.value_ranges_register nos. 4117, 4118 Passed) tests/cli/value_ranges_register.cmake: the last line of contracts/output.md
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290, cli.value_ranges_register nos. 4117, 4118, mgl.identical_output_ranges no. 5207 Passed) src/mgl/value_ranges.cpp and include/midigenesis/mgl/value_ranges.h: the 32 names ("sorted, no word twice, the same for every plan")

## Phase 4: User Story 2 - A PARAM that isn't tried is named (P2)

**Goal**: `PARAM name` for its plan. **Independent test**: the same two programs.

- [x] T004 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290 Passed) tests/core_standalone/value_ranges_register_check.cpp: `energy_entry` on a track, `density_mode` in an IN block, in a plan that compiles; nothing else added
- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.value_ranges_register nos. 4117, 4118 Passed) tests/cli/value_ranges_register.cmake: a second plan whose last line has `MUTE, PARAM density_mode, PICKUP`
- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290, cli.value_ranges_register nos. 4117, 4118, mgl.identical_output_ranges no. 5207 Passed) src/mgl/value_ranges.cpp and include/midigenesis/mgl/value_ranges.h: the list for a plan ("sorted, no entry twice"); src/cli/mgl_cli.cpp prints it

## Phase 5: User Story 3 - The end of an energy ramp is tried (P2)

**Goal**: two numbers for a ramp. **Independent test**: core.value_ranges_register_nottried.

- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290 Passed) tests/core_standalone/value_ranges_register_check.cpp: a section with one note, two numbers, the exact line for the end
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290, mgl.identical_output_ranges no. 5207 Passed) src/mgl/value_ranges.cpp: the end as a number of its own (range 0 to 1)

## Phase 6: Polish

- [x] T009 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: W6 approved 12-30, about 21:15) The owner's answer on the text W6
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.value_ranges_register_* nos. 287-290, cli.value_ranges_register nos. 4117, 4118, mgl.identical_output_ranges no. 5207 Passed) Build, and run the tests that quickstart.md names

## Dependencies & Execution Order

T001, T002, T004, T005 and T007 are committed before T003, T006 and T008. T009 waits for the owner, T010 for a build.

### Parallel Example

T001 and T002 are in different files.

## Implementation Strategy

US1 alone closes the finding; US2 and US3 make the line's words PARAM and ENERGY true and join with it.
