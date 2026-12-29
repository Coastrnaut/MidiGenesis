---
description: "Task list for MG-4759: plan and project are replaced together or not at all"
---

# Tasks: A patch or fill replaces the plan and the project together, or neither

**Input**: `specs/4759-mg-4759-plan-and-project-together/` (spec.md, plan.md, research.md, data-model.md, contracts/pair-writing.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

## Phase 1: Setup

- [ ] T001 Use `writeFilesTogether` and `outputClash` from `include/midigenesis/core/output_files.h` (MG-4754 T001..T003)

## Phase 2: Foundational

- [ ] T002 In `tests/core/util/output_files_check.cpp`, inject a failure at the second file of a plan and project pair and a failed putting back: old bytes, or a message that names each file's state and the kept copy

## Phase 3: User Story 1 - a failed write leaves the old pair (P1, MVP)

**Goal**: FR-001..FR-003, FR-006. **Independent test**: `ctest -R cli.mgl_pair_together`

- [ ] T003 [US1] Real-binary test `tests/cli/mgl_pair_together.cmake`: patch and fill in place with a project output that cannot be written; exit 3, the plan's old bytes, "no file was changed"; a new plan name does not appear; success leaves no working file
- [ ] T004 [US1] Write the pair in `cmdPatch` and `cmdFill` of `src/cli/mgl_cli.cpp` through one shared `writePair`

## Phase 4: User Story 2 - outputs and inputs are not mixed up (P2)

**Goal**: FR-004, FR-005. **Independent test**: `ctest -R cli.mgl_pair_together`

- [ ] T005 [US2] Extend `tests/cli/mgl_pair_together.cmake`: every refused pairing exits 2 with nothing written; editing in place exits 0
- [ ] T006 [US2] Refuse the pairings in `src/cli/mgl_cli.cpp` before anything is read

- [ ] T009 [US2] Print the note that names the backup in `writePair` of `src/cli/mgl_cli.cpp` (FR-008); check it in `tests/cli/mgl_pair_together.cmake`

## Phase 5: User Story 3 - compile, import and generate leave no half-written set (P2)

**Goal**: FR-007. **Independent test**: `ctest -R cli.output_never_input`

- [ ] T010 [US3] Rows c212 to c220 of R278 in `tests/cli/output_never_input.tsv`: exit 3, `no file was changed`, every file as before
- [ ] T011 [US3] Write all files in one call in `cmdCompile` and `cmdImport` of `src/cli/mgl_cli.cpp` and `cmdGenerate` of `src/cli/main.cpp`; add `projectText` with a stored plan to `src/core/project.cpp`

## Phase 6: Polish

- [ ] T007 [P] Say in `docs/mgl/README.md` that both files are replaced together or not at all
- [ ] T008 Run the plants `C:/GIT/MidiGenesis-tmp/w-4754/P4759-*.patch`: today's order (US1 red), no name check (US2 red), compile and generate one file after the other (US3 red); then the MGL area tests

## Phase 7: Joined with MG-5271 (2026-12-29)

- [ ] T012 [US1] Take `writePair` out; `savePair` of MG-5271 saves the two files; `refusePairNames` runs first, also with MG-5271's own names; the note of FR-008 follows the save (`src/cli/mgl_cli.cpp`)
- [ ] T013 [US1] An older `.bak` is as before after a save that fails at the project, and no new one is left: `writeProject` in `src/core/plan_project_pair.cpp`; cases `backup_stays_*` (Windows) in `tests/core_standalone/mg5271_pair_check.cpp`
- [ ] T015 [US1] The backup itself is written whole beside the older one and then replaces it, for every project save: `backUp` in `src/platform/platform.cpp`; cases "the backup is a whole copy" in `tests/core/util/file_io_check.cpp`
- [ ] T014 [US1] `tests/cli/mgl_pair_together.cmake` expects MG-5271's words

## Dependencies

T001 → T002, T004, T006, T011. T005 extends T003's script.

## Parallel example

T007 can be written beside any other task.

## Implementation strategy

US1 is the MVP; US2 adds the name check, US3 the other commands.
