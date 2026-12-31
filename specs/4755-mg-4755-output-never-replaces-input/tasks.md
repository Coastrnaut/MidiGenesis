---
description: "Task list for MG-4755: a command never writes its output over a file it reads"
---

# Tasks: A command never writes its output over a file it reads

**Input**: `specs/4755-mg-4755-output-never-replaces-input/` (spec.md, plan.md, research.md, data-model.md, contracts/command-table.md)

**Tests**: required. Each story has a plant that puts today's behaviour back and must turn its test red. Plants are patches in
`C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.output_never_input no. 4412, cli.part_clip no. 4065, cli.suggest_batch no. 3985, cli.chart_import no. 3946, cli.preview_fit no. 3978 and cli.r7_stats_validate no. 4142 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Use `outputClash` from `include/midigenesis/core/output_files.h` (MG-4754 T001, T002); no second comparison is written

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add the helper that prints the refusal and returns exit 2 in `src/cli/mgl_cli.cpp`, and count the name of a backup in `outputClash` of `src/core/output_files.cpp` (FR-008)

## Phase 3: User Story 1 - compile, decompile and import keep their inputs (P1, MVP)

**Goal**: FR-001..FR-004, FR-007. **Independent test**: `ctest -R cli.output_never_input`

- [x] T003 (gate 32; g34d) [US1] Real-binary test `tests/cli/output_never_input.cmake`: every output option against every input of the three commands, two outputs that are one file, bytes and backup unchanged, exit 2; an unrelated older `--out` is replaced with exit 0
- [x] T004 (gate 32; g34d) [US1] Refuse in `cmdCompile`, `cmdDecompile` and `cmdImport` of `src/cli/mgl_cli.cpp` before anything is read or written

- [x] T013 (gate 32; g34d) [US1] Allow `--project` naming `--base` in `cmdCompile` of `src/cli/mgl_cli.cpp` and print the note that names the backup (FR-001, FR-009); run it in `tests/cli/output_never_input.cmake`

## Phase 4: User Story 2 - another spelling is caught (P1)

**Goal**: FR-005. **Independent test**: `ctest -R "cli.output_never_input|core.output_files"`

- [x] T005 (gate 32; g34d) [US2] In `tests/cli/output_never_input.cmake`, name the plan by other letter case, a relative path, a short name, a hard link and a symbolic link; a spelling the system cannot make is printed as skipped

## Phase 5: User Story 3 - every other command is checked (P2)

**Goal**: FR-006. **Independent test**: `ctest -R cli.output_never_input`

- [x] T006 (gate 32; g34d) [US3] Table `tests/cli/output_never_input.tsv` (case of R278, exit code, message, command line), run line by line by `tests/cli/output_never_input.cmake`
- [x] T007 (gate 32; g34d) [US3] One list of commands with their outputs and inputs in `src/cli/main.cpp` (`commandClash`), asked once before the command runs; remove the one-line checks it replaces
- [x] T008 (gate 32; g34d) [P] [US3] Refuse in `src/cli/envelope_cli.cpp` (pool, write), `src/cli/factory_post_cli.cpp` (parity) and `src/cli/recipes_cli.cpp` (compose)
- [x] T009 (gate 32; g34d) [P] [US3] Use `isSameFile` in `src/cli/suggest.cpp` (`--batch`, `--score-batch`, `--midi-dir`) and in `cmdRegisters` of `src/cli/mgl_cli.cpp`
- [x] T010 (gate 32; g34d) [US3] Compare contracts/command-table.md with research's table of runs and explain every difference in `specs/4755-mg-4755-output-never-replaces-input/contracts/command-table.md`

- [x] T014 (gate 32; g34d) [US3] Refuse `export --dir --replace` of a song inside the bundle folder: `insideFolder` in `src/core/output_files.cpp`, used in `cmdExport` of `src/cli/main.cpp`; core check and two rows of the table (FR-010)
- [x] T015 (gate 32; g34d) [US3] One call of `outputClash` for `--out` and the made MIDI files in `suggestScoreBatch` of `src/cli/suggest.cpp`; clips in `writeListeningPackage` of `src/analysis/listening/preference_loop.cpp`; files of `src/cli/studio/studio_stats_validate.cpp`; `manifest.json` in `src/cli/studio/studio_theory_fixtures.cpp`

- [x] T016 (gate 32; g34d) [US3] `--keymap` and `--kit` (MG-4576) count as inputs of `midi-export` in `commandClash` of `src/cli/main.cpp`; four rows of the table
- [x] T017 (gate 32; g34d) [US3] `part-clip` asks for `--overwrite` and never replaces its song (FR-011): `src/export/part_clip.cpp`, `cmdPartClip` in `src/cli/main.cpp`; step 4 of `tests/cli/part_clip.cmake`, `pair_kept` in `tests/core_standalone/mg3482_part_clip_check.cpp`
- [x] T018 (gate 32; g34d) [US3] Without `--overwrite` each file of `part-clip` takes a free name only, in one step: `writePartClip` in `src/export/part_clip.cpp`; the cases "no_gap" of `pair_kept`
- [x] T019 (gate 32; g34d) `suggest --batch`, `--score-batch` and `studio stats validate` write beside an older file and then replace it: `src/cli/suggest.cpp`, `src/cli/studio/studio_stats_validate.cpp`; `tests/cli/suggest_batch.cmake`, `scripts/experiments/review/tests/score_batch_test.py`, `tests/r6/stats/r7/binding.cmake`

## Phase 6: Polish

- [x] T011 (text: docs/cli/README.md:2960 to 2972; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] State the rule in the existing-files paragraphs of `docs/mgl/README.md` and `docs/cli/README.md`
- [ ] T012 Run the plants `C:/GIT/MidiGenesis-tmp/w-4754/P4755-*.patch`: no check in the three commands (US1 red), names compared as text only (US2 red), no check in the other commands (US3 red); then the MGL and CLI area tests

## Dependencies

T001 → T002 → T004, T007. T005 and T006 extend T003's script. T010 waits for research's table.

## Parallel example

T008 and T009 touch different files from T007.

## Implementation strategy

US1 is the MVP. US2 needs no more code than US1. US3 follows command by command.
