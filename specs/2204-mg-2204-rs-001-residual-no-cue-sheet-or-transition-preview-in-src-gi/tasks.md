# Tasks: Album transition preview and cue sheet (MG-2204)

**Input**: spec.md, plan.md, data-model.md, contracts/studio-album-cues.md, quickstart.md

## Phase 1: Setup

- [x] T001 Declare the core API (CueOptions, CueRow, cueSheet, cueSheetJson, cueSheetCsv, TransitionOptions, TransitionPreview, transitionPreview) in include/midigenesis/composer/album_cues.h

## Phase 2: Foundational

- [x] T002 Song length (latest note end through the tempo map, 0 without notes) and millisecond rounding helpers in src/composer/album_cues.cpp

## Phase 3: User Story 1 - cue sheet (P1)

Independent test: three songs of known length, gap 2 -> starts 0, L1+2, L1+L2+4; last gap 0.

- [x] T003 [US1] cueSheet: rows in album order, gap rule "album" (default 2 s) or "list" ("exactly one value per transition"), values "a number from 0 to 600 seconds", `studio.usage.gap` refusals, `ws.album.cue_track` for a track without a song, in src/composer/album_cues.cpp
- [x] T004 [US1] cueSheetJson (mg.album.cue_sheet/1, `H:MM:SS.mmm`) and cueSheetCsv (header, standard CSV quoting, LF) in src/composer/album_cues.cpp
- [x] T005 [US1] `studio album cue-sheet` command (revision choice, --out folder rules, --overwrite, manifest album.cues.manifest.json) with catalogue entry in src/cli/studio/studio_album_cues.cpp; declare in src/cli/studio/studio_core.h and register in src/cli/studio/studio_commands.cpp
- [x] T006 [P] [US1] Core checks for rows, gaps, CSV quoting and refusals in tests/core_standalone/album_cues_check.cpp

## Phase 4: User Story 2 - transition preview (P1)

Independent test: two songs with notes at known times; check the notes in the file and their times.

- [x] T007 [US2] transitionPreview: windows (tail and head "above 0 and at most 600 seconds", `studio.usage.window`), note cut at window edges, zero-length notes dropped, part B offset = window A length + gap, in src/composer/album_cues.cpp
- [x] T008 [US2] Tempo carry (tempo at window start placed at part start, changes inside the window kept) and controller carry (last value before the window start placed at part start) in src/composer/album_cues.cpp
- [x] T009 [US2] Channel and program rules (keep, free channel, program sent again at part B start; drums stay on channel 9 with the kit sent again when it differs) and the mg.album.transition/1 report in src/composer/album_cues.cpp
- [x] T010 [US2] `studio album transition --from N` (studio.usage.from, --tail, --head, --gap, --wav with the built-in sounds, files transition-NN-MM.mid/.json/.wav and manifest) in src/cli/studio/studio_album_cues.cpp
- [x] T011 [P] [US2] Core checks for note windows, tempo carry, channel rules, controller carry and planted faults (a builder that keeps notes outside the window, or that drops the program re-send, is caught) in tests/core_standalone/album_cues_check.cpp

## Phase 5: User Story 3 - nothing else changes (P2)

- [x] T012 [US3] CLI test `backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview` (temporary project, three songs, cue sheet values, CSV, transition notes read back from the SMF, WAV present with --wav, refusals, reruns byte-identical, album head token unchanged) in tests/cli/studio/album_cues/album_cues.cmake, registered in tests/cli/CMakeLists.txt; register core.album_cues
- [x] T013 [US3] Gate core-step rows for the new tests in tests/governance/gate_core_step/core-step-dropped-tests.tsv when the core filter drops them, and honesty entries in tests/r6/end_user_paths/honesty-reasons.json when a new driver uses PASS_REGULAR_EXPRESSION (result: no rows needed: core.album_cues matches the gate core filter, and the CLI test is registered only with midigenesis_ws and the studio host, like cli.studio_album_links, which is not in the core inventory)

## Phase 6: Polish

- [x] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json and the studio parity/coverage maps (tests/cli/studio/parity/parity-map.json, tests/cli/studio/audit/coverage-map.json) and any generated CLI reference the checks require
- [ ] T015 Build midigenesis_ws and mg_core_tests, run `^(core\.album_cues|backlog\.cap_0563\.|cli\.(r6_studio_album_arc|studio_album_links|r6_album_relations)|governance\.(interface_index|r6_test_honesty))$`, record the results in the spec folder

## Dependencies

T001 -> T002 -> US1 (T003-T006) and US2 (T007-T011) -> US3 (T012-T013) -> Polish. US1 and US2 share only the header and helpers.

## Parallel

T006 and T011 can be written beside the implementation tasks.

## Strategy

MVP: US1 (the cue sheet). Then US2, then the end-to-end test and registries.

## Phase 7: Convergence

- [ ] T016 Add a case to tests/cli/studio/album_cues/album_cues.cmake where --out names a folder inside the project and both commands refuse with studio.output.inside_project per FR-013 (partial)
- [ ] T017 State in contracts/studio-album-cues.md and data-model.md that muted tracks are left out of the transition preview (the preview plays what the song plays) per FR-007 (unrequested)
