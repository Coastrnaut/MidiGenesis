---
description: "Task list for MG-4759: plan and project are replaced together or not at all"
---

# Tasks: A patch or fill replaces the plan and the project together, or neither

**Input**: `specs/4759-mg-4759-plan-and-project-together/` (spec.md, plan.md, research.md, data-model.md, contracts/pair-writing.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.mgl_pair_together no. 4414, core.mg5271_pair no. 5313, core.output_files no. 598 and cli.output_never_input no. 4412 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Use `writeFilesTogether` and `outputClash` from `include/midigenesis/core/output_files.h` (MG-4754 T001..T003)

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) In `tests/core/util/output_files_check.cpp`, inject a failure at the second file of a plan and project pair and a failed putting back: old bytes, or a message that names each file's state and the kept copy

## Phase 3: User Story 1 - a failed write leaves the old pair (P1, MVP)

**Goal**: FR-001..FR-003, FR-006. **Independent test**: `ctest -R cli.mgl_pair_together`

- [x] T003 (gate 32; g34d) [US1] Real-binary test `tests/cli/mgl_pair_together.cmake`: patch and fill in place with a project output that cannot be written; exit 3, the plan's old bytes, "no file was changed"; a new plan name does not appear; success leaves no working file
- [x] T004 (replaced by T012: `writePair` is taken out again; gate 32; g34d) [US1] Write the pair in `cmdPatch` and `cmdFill` of `src/cli/mgl_cli.cpp` through one shared `writePair`

## Phase 4: User Story 2 - outputs and inputs are not mixed up (P2)

**Goal**: FR-004, FR-005. **Independent test**: `ctest -R cli.mgl_pair_together`

- [x] T005 (gate 32; g34d) [US2] Extend `tests/cli/mgl_pair_together.cmake`: every refused pairing exits 2 with nothing written; editing in place exits 0
- [x] T006 (gate 32; g34d) [US2] Refuse the pairings in `src/cli/mgl_cli.cpp` before anything is read

- [x] T009 (gate 32; g34d) [US2] Print the note that names the backup in `writePair` of `src/cli/mgl_cli.cpp` (FR-008); check it in `tests/cli/mgl_pair_together.cmake`

## Phase 5: User Story 3 - compile, import and generate leave no half-written set (P2)

**Goal**: FR-007. **Independent test**: `ctest -R cli.output_never_input`

- [x] T010 (gate 32; g34d) [US3] Rows c212 to c220 of R278 in `tests/cli/output_never_input.tsv`: exit 3, `no file was changed`, every file as before
- [x] T011 (gate 32; g34d) [US3] Write all files in one call in `cmdCompile` and `cmdImport` of `src/cli/mgl_cli.cpp` and `cmdGenerate` of `src/cli/main.cpp`; add `projectText` with a stored plan to `src/core/project.cpp`

## Phase 6: Polish

- [x] T007 (text; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Say in `docs/mgl/README.md` that both files are replaced together or not at all
- [ ] T008 Run the plants `C:/GIT/MidiGenesis-tmp/w-4754/P4759-*.patch`: today's order (US1 red), no name check (US2 red), compile and generate one file after the other (US3 red); then the MGL area tests
  Note 2027-01-01: with the third plant `cli.mgl_pair_together` stayed green (closeout/plant-MG-4759-P4759-3-one-after-the-other.log), because no case let `mgl compile`,
  `mgl import` or `generate` fail at the second file. Part 4 of tests/cli/mgl_pair_together.cmake does so now (not built, not run yet). The third plant must be run again: part 4 must turn red

## Phase 7: Joined with MG-5271 (2026-12-29)

- [x] T012 (gate 32; g34d) [US1] Take `writePair` out; `savePair` of MG-5271 saves the two files; `refusePairNames` runs first, also with MG-5271's own names; the note of FR-008 follows the save (`src/cli/mgl_cli.cpp`)
- [x] T013 (gate 32; g34d) [US1] An older `.bak` is as before after a save that fails at the project, and no new one is left: `writeProject` in `src/core/plan_project_pair.cpp`; cases `backup_stays_*` (Windows) in `tests/core_standalone/mg5271_pair_check.cpp`
- [x] T015 (gate 32; g34d) [US1] The backup itself is written whole beside the older one and then replaces it, for every project save: `backUp` in `src/platform/platform.cpp`; cases "the backup is a whole copy" in `tests/core/util/file_io_check.cpp`
- [x] T014 (gate 32; g34d) [US1] `tests/cli/mgl_pair_together.cmake` expects MG-5271's words

## Dependencies

T001 → T002, T004, T006, T011. T005 extends T003's script.

## Parallel example

T007 can be written beside any other task.

## Implementation strategy

US1 is the MVP; US2 adds the name check, US3 the other commands.
