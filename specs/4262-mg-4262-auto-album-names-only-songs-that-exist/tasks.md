# Tasks: The automatic album names only songs that exist (MG-4262)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/album-truth.md

**Tests**: written first for each acceptance point. A box is ticked only from a log of a build or a test run.

## Phase 1: Setup

- [ ] T001 Register `cli.album_names_real_songs` in tests/cli/CMakeLists.txt and `core.r6_album_missing_track` where `core.r6_auto_album_loop` is registered

## Phase 2: Foundational

- [ ] T002 The error of a text that is not turned into notes keeps its line, code and message, and `checkPlanText` gives it, in include/midigenesis/orchestration/autonomy_loop.h and src/orchestration/autonomy/autonomy_loop.cpp

## Phase 3: User Story 1 - A song text with a mistake stops the album at the start (P1)

**Goal**: a refused run names every bad text and writes nothing. **Independent test**: cases 1 and 2 of the script.

- [ ] T003 [US1] Test: one bad text, two bad texts, an empty text, a dry run; exit 5, code `orch.auto.loop.plan`, track, line, message, "Nothing was written", the files of the workspace unchanged, in tests/cli/studio/auto_album/album_names_real_songs.cmake
- [ ] T004 [US1] Test: the app's way (`runAlbumOnStore`) refuses with the same code and message and creates no branch, in tests/r6/autonomy/album/album_missing_track_check.cpp
- [ ] T005 [US1] `checkTrackPlans` for all texts in include/midigenesis/composer/autonomous_album.h and src/composer/autonomous_album.cpp, called in src/cli/studio/studio_auto.cpp before the services are opened and in src/composer/album_loop_view.cpp
- [ ] T021 [US1] Test: a run with mock scripts asks the mock model when the texts are good, and makes no session, which every request needs, when it is refused, in tests/r6/autonomy/album/album_missing_track_check.cpp (its registration in tests/core/CMakeLists.txt gives the repository's folder)

## Phase 4: User Story 2 - A song that failed later is not in the album (P1)

**Goal**: a missing song is named and never stored as a song. **Independent test**: the Qt-free check.

- [ ] T006 [US2] Test: a run whose second track, or every track, produces nothing; outcome `tracks_missing`, or the other outcome when it stopped for another reason; `""` in `track_branches`; `missing_tracks`; the saved album; an older song named by the brief is not kept; the first song unchanged, in tests/r6/autonomy/album/album_missing_track_check.cpp
- [ ] T007 [US2] Missing tracks in the run, the saved album and the outcome in include/midigenesis/composer/autonomous_album.h and src/composer/autonomous_album.cpp
- [ ] T008 [US2] The warning line and the new outcome in the reply and the catalog row in src/cli/studio/studio_auto.cpp
- [ ] T022 [US2] Test: the view of a stored run has the `missing_tracks` of the run, and none for a good run, in tests/r6/autonomy/album/album_missing_track_check.cpp; the panel names the missing track of a stored run, no text of the panel holds `tracks_missing`, and `studio auto album-status` gives the same list, in tests/gui/test_album_loop_panel.cpp (`missingTrackIsNamed`)
- [ ] T023 [US2] `missing_tracks` and `track_warnings` in `composer::albumLoopView`, absent without one, in include/midigenesis/composer/album_loop_view.h and src/composer/album_loop_view.cpp, with the catalog row of album-status in src/cli/studio/studio_auto.cpp

## Phase 5: User Story 3 - A silent part is mentioned (P2)

**Goal**: four commands pass on the warnings. **Independent test**: cases 3 to 6 of the script.

- [ ] T009 [US3] Test: a silent bass and a replaced bass through `album add-track` (JSON and text), `studio album add-track`, `studio auto run` and `studio auto album`; the same commands with a good text have no new field and no warning, in tests/cli/studio/auto_album/album_names_real_songs.cmake
- [ ] T018 [US3] Test: a repair of the loop that replaces the silent part takes its warning away, and a kept song keeps it, in tests/r6/autonomy/album/album_missing_track_check.cpp
- [ ] T010 [US3] Take over the shared list of MG-4274 by merging feat/mg-4274-engine-that-played once its code is committed
- [ ] T011 [US3] Swaps of a read song text in include/midigenesis/workspace/legacy_import.h and src/workspace/legacy_import.cpp; warnings and swaps in src/cli/studio/studio_album_export.cpp and src/cli_ws/ws_cli.cpp
- [ ] T012 [US3] Warnings and swaps of the final song in the loop, following the repairs, in include/midigenesis/orchestration/autonomy_loop.h and src/orchestration/autonomy/autonomy_loop.cpp
- [ ] T013 [US3] Track warnings of the album run in src/composer/autonomous_album.cpp; both replies in src/cli/studio/studio_auto.cpp
- [ ] T024 [US3] Test: an album with a silent bass, with a replaced bass, of good songs and with a mistake, made in the panel; the note names track, part, asked engine and what became of it, the good run has no list and the closing sentence of before, and `studio auto album-status` gives the same as the panel; a panel that cannot read the record of its run says so; in tests/gui/test_album_loop_panel.cpp (`enginesAreTold`, `unreadableRecordIsTold`)
- [ ] T025 [US3] The list "Missing songs and warnings", the words for `tracks_missing` and the sentence for a record that cannot be read, in src/gui/album_loop_panel.h and src/gui/album_loop_panel.cpp

## Phase 6: Polish

- [ ] T014 Test that a good run gives the replies and songs of before: compare the replies of this program with those of the program before the change for one good brief, times, random ids and the number `engine_swap_count` taken out, and keep the log
- [ ] T015 The new outcome, refusal and fields in docs/cli/README.md and the generated files under tests/resources/generated/reference/, confirmed by the catalog tests
- [ ] T016 Planted faults outside the repository: no check of the texts, a missing track named as a song with `satisfied`, dropped warnings, a view without the two lists, a panel without its list, the stored word `tracks_missing` in the panel. Each must make a named case fail
- [ ] T017 Run the new tests red on the code before the change and green after it, then the tests listed in quickstart.md

## Dependencies

- T002 before T005. T005 and T007 are independent of each other. T010 before T011 to T013. T008 after T007.
- T003 and T004 can be written side by side, and so can T006 and T009. T007 before T023, T013 and T023 before T025.

## Implementation Strategy

Story 1 alone already ends the false success in practice. Then story 2, which guards the case that story 1 cannot see. Story 3 comes last, because it
waits for the shared list.

## Phase 7: Convergence

- [ ] T019 The number `engine_swap_count`, also 0, in `midigenesis_ws album add-track`, and not in the three studio replies that E29, E31 and E32 record (contracts/album-truth.md, part 3); test: `expect_number` and the checks beside it in tests/cli/studio/auto_album/album_names_real_songs.cmake, per FR-009, FR-010 (partial)
- [ ] T020 Record why a missing track is tested on the album run itself and not through the command: the first pass of the command uses only texts that were checked, so no input makes a track fail there (src/composer/autonomous_album.cpp, `trackLoop`), or find such an input, per US2/AC1 (partial)

## Phase 8: Convergence

- [ ] T026 After a repair of some bars, the warnings that depend on the notes (cadence, voicing, tuning) are those of the repaired song: `mgl::noteWarnings` in include/midigenesis/mgl/compiler.h and src/mgl/compiler.cpp, `renewNoteWarnings` in src/orchestration/autonomy/autonomy_loop.cpp; tests `core.note_warnings` (tests/core_standalone/note_warnings_check.cpp) and `checkRenewed` in tests/r6/autonomy/album/album_missing_track_check.cpp. Written, not yet built or run; per FR-008 (partial)
- [ ] T027 The planted fault planted-4262-old-warnings-after-repair.patch makes `core.r6_album_missing_track` fail in the case `renewed`, per FR-008 (partial)
- [ ] T028 A compile gives the same warnings, letter for letter and in the same order, as before the cadence, voicing and tuning texts were moved into shared functions: the tests of the compiler named in the run list stay green, per FR-010 (partial)
