# Tasks: Album layer (MG-629)

**Input**: Design documents from `specs/629-mg-629-album-layer/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: Test-first is mandatory (constitution V). Tests are written before implementation and the failing run is
saved as `.autonomy/evidence/MG-629/red-phase.log`.

## Phase 1: Setup

- [X] T001 Copy the P0 plans unchanged to tests/fixtures/album/01_ignition.mgl, 02_long_watch.mgl, 03_squall_line.mgl, 04_first_light.mgl and write tests/fixtures/album/album.json (bible from docs/lab/ep-pilot/BIBLE.md, 4 planned tracks in a shuffled order, no branches)
- [X] T002 Declare the public interfaces (stubs returning "not implemented") in include/midigenesis/composer/album.h and include/midigenesis/workspace/album_store.h per contracts/album-core.md

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/album_check.cpp (`core.album`): schema/validation negatives ("tracks 0..16, ids unique", "margin 0..0.25", "tempo_band min <= max, 20..300", "keys 1..6 unique", motif name `[A-Z][A-Z0-9_]{0,31}`, unknown fields, canonical bytes <= 12288), canonical round-trip bytes and hash (FR-001..003)
- [X] T004 Extend album_check.cpp with readings (plan energy bar-weighted with default 0.5, notes/s, mean velocity, combined), arc check rules incl. margin cases built from P0 numbers, not-applicable rules for 1-2 tracks, key flow distances, sequencing determinism over all 24 orders and the hand-computed oracle order, local search for 10 tracks, 8-track exhaustive sequencing under 1 s (FR-007..010, NFR-003)
- [X] T005 Extend album_check.cpp with AlbumService over MemoryWorkspaceStore: first commit, round-trip, stale refusal, assistant refusal, read-only refusal, unknown branch refusal, failed store commit stores nothing, add-track atomic (song version + album revision), history, corrupt detection (FR-004..006)
- [X] T006 Extend album_check.cpp with the export bundle: 4 .mid + 4 .mgl + manifest, names NN-slug, hashes match, .mid parse back with equal note counts, .mgl re-parses, refusal without plan/song (FR-011)
- [X] T007 Write tests/scripts/album_cli_check.py (`workspace.album_cli`) over midigenesis_ws: create, album set, 4x add-track, sequence preview/apply, check, history, export, reopen round-trip, stale exit 7, existing folder refused, folder inside workspace refused (FR-004, FR-011, FR-012, SC-001..005)
- [X] T008 Register `core.album` in tests/CMakeLists.txt and `workspace.album_cli` (RUN_SERIAL) in tests/workspace_cli.cmake; build and run to capture .autonomy/evidence/MG-629/red-phase.log

## Phase 3: User Story 1 - durable album (P1)

**Goal**: album model persisted through the workspace. **Independent test**: T003, T005.

- [X] T009 [US1] Implement model, validation, JSON and canonical form in src/composer/album.cpp
- [X] T010 [US1] Implement AlbumService head/history/commit/addTrack with stale, permission and branch checks inside one write transaction in src/workspace/album_store.cpp

## Phase 4: User Story 2 - sequencing (P1)

**Goal**: deterministic arc-template order. **Independent test**: T004 sequencing part.

- [X] T011 [US2] Implement key parsing, key flow, templateSlots, sequenceAlbum (exhaustive <= 8, local search above) and applySequence in src/composer/album.cpp

## Phase 5: User Story 3 - arc check (P1)

**Goal**: report with defined energy and margin. **Independent test**: T004 readings/check part.

- [X] T012 [US3] Implement planEnergyOf, measuredReadings, plannedReadings, checkArc and JSON reports in src/composer/album.cpp; AlbumService::readings in src/workspace/album_store.cpp

## Phase 6: User Story 4 - export (P2)

**Goal**: folder with manifest. **Independent test**: T006, T007 export part.

- [X] T013 [US4] Implement trackFileStem and exportBundle in src/composer/album.cpp; AlbumService::exportInputs in src/workspace/album_store.cpp
- [X] T014 [US4] Implement `midigenesis_ws album show|set|add-track|sequence|check|history|export` in src/cli_ws/ws_cli.cpp (lock for writes, temporary sibling folder and rename for export, exit-code mapping)

## Phase 7: Polish

- [X] T015 [P] Document the album commands in docs/guides/workspace-cli.md
- [X] T016 Release build + `ctest -R "^(core\.album|workspace\.album_cli|workspace\.ws_cli.*|core\.workspace_service_standalone)$"`, core-only Release build + `core.album`; logs in .autonomy/evidence/MG-629/
- [X] T017 Evidence README in .autonomy/evidence/MG-629/README.md (source revision, commands, pass counts, limitations)

## Dependencies

T001-T002 → T003-T008 (red) → T009-T010 (US1) → T011 (US2) → T012 (US3) → T013-T014 (US4) → T015-T017.
US2 and US3 share src/composer/album.cpp, so they run sequentially.

## Parallel opportunities

T003-T006 (one file, sequential) can run beside T007 (Python); T015 beside T016.

## Implementation strategy

MVP = US1 (durable album). Then US2+US3 (sequencing and check share readings), then export and CLI.

## Optional real validation (not required, not run here)

- Owner listening of the exported fixture order against a shuffled order (production-strategy 4.4); human-only.

## Phase 8: Convergence

- [X] T018 Record in .autonomy/evidence/MG-629/README.md that the export clean-up after a mid-write failure (temporary sibling folder removed) is implemented but not fault-injected per Spec Edge Cases (partial)
