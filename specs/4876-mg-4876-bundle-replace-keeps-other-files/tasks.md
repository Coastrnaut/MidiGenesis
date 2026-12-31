---
description: "Task list for MG-4876: replacing a song bundle never removes the person's other files"
---

# Tasks: Replacing a song bundle never removes the person's other files

**Input**: `specs/4876-mg-4876-bundle-replace-keeps-other-files/` (spec.md, plan.md, research.md, data-model.md, contracts/refusal.md)

**Tests**: required. Plants are patches in `C:/GIT/MidiGenesis-tmp/w-4754/` and are never committed.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: export.bundle_safety no. 4683, test_recovery_messages no. 2054, core.r6_studio_export_manifest no. 406 and cli.album_export_contracts no. 4185 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Merge the branch of MG-4846 (it holds MG-4755's refusal of a song inside the bundle folder in `src/cli/main.cpp`)

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Add `otherFiles` and `otherFilesError` to `src/export/bundle_recovery.h` and `src/export/bundle_recovery.cpp`, and `otherFilesInBundle` to `include/midigenesis/export/package.h`: every entry of data-model.md, at most 10 names and the number of the rest (FR-001, FR-003)

## Phase 3: User Story 1 - files I put into the bundle survive (P1, MVP)

**Goal**: FR-001..FR-003, FR-005, FR-007. **Independent test**: `ctest -R "export.bundle_safety|cli.output_never_input|core.r6_studio_export_manifest"`

- [x] T003 (gate 32; g34d) [US1] Add the cases `replace_keeps_own_file`, `replace_keeps_own_deep_files`, `replace_keeps_many_files` and `replace_system_files` to `tests/export/bundle_safety/bundle_interrupted_cases.cpp` and `expected.txt`
- [x] T004 (gate 32; g34d) [P] [US1] Add the refused export with the real program to `tests/cli/output_never_input.cmake`, then the same export without the file
- [x] T005 (gate 32; g34d) [P] [US1] Add a bundle with `vocal.wav` to `tests/cli/studio/album_export/studio_album_export_check.cpp`, with and without `--dry-run`, then without the file
- [x] T006 (gate 32; g34d) [US1] Refuse in `exportBundle` of `src/export/package.cpp` before the staging folder is made
- [x] T007 (gate 32; g34d) [US1] Refuse in `src/cli/studio/studio_album_export.cpp` before the output names are checked

## Phase 4: User Story 2 - the studio tells me instead of asking (P1)

**Goal**: FR-006. **Independent test**: `test_recovery_messages otherFilesInBundle`, offscreen

- [x] T008 (gate 32; g34d) [US2] Add the slot `otherFilesInBundle` to `tests/gui/test_recovery_messages.cpp`: no question, the file named, the folder unchanged; without the file the question without the words about own files
- [x] T009 (gate 32; g34d) [US2] Add the code `bundle.other_files` to `src/shell/recovery.cpp` and `otherFiles` to `include/midigenesis/shell/recovery.h`; skip the question and change its text in `src/gui/mainwindow.cpp`

## Phase 5: User Story 3 - a file that arrives during the export survives too (P2)

**Goal**: FR-002, FR-004. **Independent test**: `ctest -R export.bundle_safety`

- [x] T010 (gate 32; g34d) [US3] Add the cases `own_file_meanwhile` and `own_file_after_move` to `tests/export/bundle_safety/bundle_interrupted_cases.cpp`
- [x] T011 (gate 32; g34d) [US3] Check under the lock before the moves and before the removal in `src/export/package.cpp`

## Phase 6: Polish

- [x] T012 (text: docs/cli/README.md:2924; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Say it in the `export` row of `docs/cli/README.md`
- [ ] T013 Run the plants: `P4876-1` turns the lines `replace_keeps_*` of `export.bundle_safety` red (without the replace choice), `P4876-2` the line `own_file_meanwhile`, `P4876-3` the line `own_file_after_move`, `P4876-4` (today's behaviour) all four tests; then the existing bundle tests (SC-003)

## Dependencies

T001 → T002 → T006, T007, T009, T011. T006 and T011 change one file and follow each other.

## Parallel example

T004, T005 and T012 change different files.

## Implementation strategy

US1 is the MVP: it protects the files on every route, because the exporter itself refuses. US2 and US3 make the refusal visible and close the gap in time.
