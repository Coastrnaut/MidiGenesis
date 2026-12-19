# Tasks: Album bible and track list (MG-1724)

**Input**: spec.md, plan.md, contracts/album-create-tracks.md. **Tests**: requested (the AC test).

## Phase 1: Setup

- [x] T001 Catalogue parameters `tracks` and `track_titles` and the `track_list` output in the `album create` row of src/cli/studio/studio_album_export.cpp

## Phase 2: User Story 1 - bible and track list (P1)

- [x] T002 [US1] `plannedTracks` (ids, titles, keys cycled, tempo middle of the band, slots, energies; refusals) in src/cli/studio/studio_album_export.cpp
- [x] T003 [US1] `cmdAlbumCreate`: refuse the options with `--file`, store the planned tracks with the bible in one revision, print `track_list` only with the options, in src/cli/studio/studio_album_export.cpp
- [x] T004 [US1] Acceptance script tests/cli/studio_album_create_tracks.cmake (four tracks, titles, four refusals, unchanged default) registered as `backlog.cap_0265.ac01_run_album_bible_track_list_request` in tests/cli/CMakeLists.txt

## Phase 3: Polish

- [x] T005 Build midigenesis_ws and run the AC test and the album CLI tests (`cli.studio_album_links`, `^r6.*album`)
- [x] T006 Regenerate the checked-in outputs of the catalogue entry with `cmake -DBUILD=OFF -P cmake/regen_generated.cmake` and commit them: tests/resources/generated/reference/cli/command-catalog.md, tests/resources/generated/reference/cli/cli-reference.md, scripts/experiments/studio.py, tests/resources/generated/reference/interfaces/interface-index.json (FR-005; done in edc4641a06)

## Tasks step (Skill tool, 2026-12-19)

Re-run through `/speckit-tasks`: FR-001..005 and SC-001..003 map to T001-T006. The plan step named the generated outputs
under FR-005, so T006 was added (already done). The titles-only count and repeated titles of the contract are covered
by T002.

## Implement step (Skill tool, 2026-12-19)

Re-run through `/speckit-implement`: checklists pass (cli 17/17, requirements all ticked), T001-T006 are done and
marked; no task open, so no code changed. The AC test is rerun with the group's final test run.

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: backlog.cap_0265.ac01_run_album_bible_track_list_request passed.
