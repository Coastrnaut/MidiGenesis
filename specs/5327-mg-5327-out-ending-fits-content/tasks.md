# Tasks: MIDI is never written over a project, plan or chart (MG-5327)

**Input**: `specs/5327-mg-5327-out-ending-fits-content/` (spec, plan, research, data-model, contracts/refusal.md, quickstart)

**Tests**: required and written first. A box is ticked only from a named log of the shared build (TICK-RULE.md).

## Phase 1: Setup

None.

## Phase 2: Foundational

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.output_files no. 598 Passed) New case in `tests/core/util/output_files_check.cpp`: each of the three endings in small and capital letters, a project under another name, a damaged project, a project with a long plan, a link, a MIDI file, no file, a folder, the added way on (data-model.md)
- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.output_files no. 598, cli.midi_over_song no. 4413 Passed) `midiOverSong` in `include/midigenesis/core/output_files.h` and `src/core/output_files.cpp`: ending first, then the first 512 bytes (FR-001, FR-002, FR-004)

## Phase 3: User Story 1 - A project is never replaced by MIDI (P1)

**Independent test**: `cli.midi_over_song`

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.midi_over_song no. 4413 Passed) `tests/cli/midi_over_song.cmake`, registered in `tests/cli/CMakeLists.txt`: each of the 13 commands with `--out` naming a project, a project called `kept.mid` and `BIG.MGPROJ`; exit 2, the words of contracts/refusal.md, the folder's files and bytes as before (FR-002, FR-003, FR-005, SC-001, SC-002)
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.midi_over_song no. 4413, cli.mg4160.* no. 5305 to 5308 Passed) Table and question before the command runs in `src/cli/main.cpp`; the names of `cmdExportPlanned` in the same file (FR-005)
- [x] T005 [P] [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.midi_over_song no. 4413 Passed) The question in `cmdCompile` of `src/cli/mgl_cli.cpp` and in `cmdCompose` of `src/cli/recipes_cli.cpp` (FR-005)

## Phase 4: User Story 2 - A name for a plan or a chart is refused too (P1)

**Independent test**: `cli.midi_over_song`

- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.midi_over_song no. 4413 Passed) In `tests/cli/midi_over_song.cmake`: `.mgl` and `.mgchart` for each command, with and without such a file; `kick-lock` still writes a chart (FR-001)

## Phase 5: User Story 3 - Everything else stays (P1)

**Independent test**: `cli.midi_over_song`, `cli.output_never_input`

- [x] T007 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.midi_over_song no. 4413 Passed) In `tests/cli/midi_over_song.cmake`: `--out new.mid`, over an older MIDI file, `new.dat`, `shape --out new.mgproj` over a project (with its `.bak`) and `generate --read-back --out x.mgproj` run as before (FR-006)
- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, last section, sha256 6197395896, read at 2a09e6ba67; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: the area tests Passed, log noted) Run the earlier tests of the 13 commands (SC-003): the area tests of tests/cli, log noted in plan.md "Results"

## Phase 6: Polish

- [x] T009 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d, with reads-5326-5327.md) `docs/cli/README.md`, "Existing files": name the refusal (FR-007); new words into closeout/words-g17.md for the owner's yes
- [ ] T010 Planted fault SC-001: the question is left out of `src/cli/main.cpp`; `cli.midi_over_song` turns red (waits for the owner's yes on plants)
- [ ] T011 Planted fault SC-002: only the ending is judged in `src/core/output_files.cpp`; `core.output_files` and `cli.midi_over_song` turn red (waits likewise)
- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, last section, sha256 6197395896, read at 2a09e6ba67; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: cli.midi_over_song no. 4413 Passed) Run quickstart.md and note the log in plan.md "Results"

## Dependencies

T001 and T003 before the code. T002 before T004 and T005. T009 can go beside them. Smallest useful part: User Story 1.
