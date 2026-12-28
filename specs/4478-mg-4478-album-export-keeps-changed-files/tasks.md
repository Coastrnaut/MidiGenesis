# Tasks: album export keeps changed files (MG-4478)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/album-export-changed-files.md, quickstart.md.
**Tests**: required (spec FR-006); each planted test goes red without its rule, then green (SC-003).

## Phase 1: Setup

- [x] T001 Check that MG-4915's `notAsWritten` (include/midigenesis/core/written_folder.h, src/core/written_folder.cpp, taken in e3ed2ef25d) is on this branch and reachable from src/cli/studio/studio_album_export.cpp through mg_core (checked: e3ed2ef25d; mg_studio_cli links mg_core)

## Phase 2: User Story 1 - an edited file is never overwritten silently (P1)

**Independent test**: export, change one byte of one exported file, export again with `--overwrite`: refused, named, every file kept.

- [x] T002 [US1] Test ALB-S1 in tests/cli/studio/album_export/studio_album_export_check.cpp: export to a fresh folder under the test's own temporary root, change one byte of `01-ignition.mid`, `--overwrite` exits 7 with `studio.output.exists` and the one-file owner wording; every file in the folder keeps its bytes; a dry run gives the same refusal and writes nothing
- [x] T003 [US1] Test ALB-S3 in the same file: with `--replace-changed 01-ignition.mid` (CLI) and with `replace_changed` (JSON params) the export succeeds and the file equals a clean export; two changed files give the plural wording "were kept ... Name them"; a name not changed or not written is ignored
- [x] T004 [US1] Test ALB-S4 in the same file: a file with an export's name that the manifest does not list, and the case with no readable manifest, are refused and kept
- [x] T005 [US1] In src/cli/studio/studio_album_export.cpp `cmdAlbumExport`, after `checkTargets` and before `manifestPlace`, when `overwrite` is set (dry run included): read the old `album.export.manifest.json` files[] (name, sha256), call `notAsWritten` on the folder with that list, keep only names the export writes (not the manifest), drop names given in `replace_changed`, and refuse with `studio.output.exists` (exit 7) naming up to three sorted names then "and <N> more", in the singular or plural owner wording of the contract
- [x] T006 [US1] Add the string parameter `replace_changed` (comma-separated file names) to the album export schema (around line 1711 of src/cli/studio/studio_album_export.cpp) and the CLI option `--replace-changed NAME[,NAME...]`
- [x] T007 [US1] Review the MG-1282 test in tests/cli/studio/album_export/studio_album_export_check.cpp (lines ~381-401, its folder ends with the old manifest removed): any later `--overwrite` on that folder is now refused, so give later steps a fresh folder or name the files, and record the change in the test's comment (79e827f667 adds the comment; the review is for an outside reader)

## Phase 3: User Story 2 - unchanged files are replaced as before (P1)

- [x] T008 [US2] Test ALB-S2 in tests/cli/studio/album_export/studio_album_export_check.cpp: two exports with `--overwrite` and no edit give the same files, output and exit 0; a `mix.wav` beside them is neither named nor changed

## Phase 4: Plants and checks (after gate 6)

- [x] T009 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/make_plants.py: p28-name-only (a listed name counts as unchanged whatever its content; expected red ALB-S1) and p29-option-ignored (`replace_changed` not read; expected red ALB-S3); `git apply --check` on HEAD (log: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/t009-apply-check.log; run6.sh rounds G1, G2)
- [ ] T010 After gate 6: build mg_core_tests and midigenesis_studio_core through the build token, run `core.r6_studio_album` green, then each plant red with its own failure and green again, through run6.sh; logs in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/
- [ ] T011 Converge through the Skill tool after T010; tick tasks only from their logs

## Dependencies

T001 → T002-T004 (tests first, red until T005-T006) → T005 → T006 → T007; T008 any time after T001; T009 after T005-T006; T010 after gate 6 and T009; T011 last.
