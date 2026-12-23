# Tasks: One creation path for every new song (MG-2179)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/new-song-creation.md

**Test regex (targeted run)**: `^(backlog\.cap_0542b\.ac01_one_new_song_creation_path|core\.composer_new_song|test_new_song_routes|test_quick_start_wizard|test_simple_mode|cli\.pad_bass_guard_new_songs|core\.workspace_service_standalone|governance\.r6_test_honesty)$` plus the CLI and studio suites (src/cli_ws and src/cli/studio change); GUI tests with `QT_QPA_PLATFORM=offscreen`.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/2179-mg-2179-song-workspace-system-create-part-2/RESUME.md

## Phase 2: Foundational

- [ ] T002 Add an optional `const Json& createdEventExtra = {}` argument to `WorkspaceService::create` in include/midigenesis/workspace/service.h and merge its keys into the `workspace.created` payload in src/workspace/service.cpp (~l.473); every existing caller unchanged (default empty)
- [ ] T003 Create include/midigenesis/composer/new_song.h and src/composer/new_song.cpp: `enum class NewSongRoute {Wizard, AiWindow, Cli}` with names "wizard" / "ai_window" / "cli"; `NewSongRequest{title, route}` ("trimmed; empty after trimming → \"Untitled song\" (`composer::kUntitledFolder`)"); `createNewSong(WorkspaceStore&, const NewSongRequest&, IdGenerator&, Clock)` calling `WorkspaceService::create` with `{"newSong": {"route": <name>}}`
- [ ] T004 In the same files add `InitialWorkspaceSummary initialWorkspaceSummary(StoreReader&)` (fields per data-model.md: title; branches sorted by name; sequence-1 version hashes, plan state, author, reason, track count; sorted event kinds naming that version; route reported) and `std::vector<std::string> compareInitialWorkspaces(a, b)` ("`route` is never compared")

## Phase 3: User Story 1 - every new song starts the same (P1)

**Independent test**: `backlog.cap_0542b.ac01_one_new_song_creation_path`

- [ ] T005 [US1] Add `Status StudioDocument::createNewSong(const QString& dir, const QString& title, composer::NewSongRoute)` in src/gui/document.h and src/gui/document.cpp: the attach path of attachImpl whose create step (~l.1054) calls `composer::createNewSong`; as a backstop behind the routes' own occupied-folder refusals (whose texts stay), refuse with `doc.new_song.exists` and create nothing when the folder already holds a song, instead of opening it; generic `attachWorkspace` keeps its fallback
- [ ] T006 [US1] Wizard: replace `doc_->attachWorkspace(...)` at src/gui/quick_start_wizard.cpp:306 with `doc_->createNewSong(..., NewSongRoute::Wizard)`; messages unchanged
- [ ] T007 [US1] AI window: replace `doc->attachWorkspace(...)` at src/gui/ai_new_song_window.cpp:115 with `doc->createNewSong(..., NewSongRoute::AiWindow)`; the chart import stays the second version
- [ ] T008 [US1] CLI: in `cmdCreate` src/cli_ws/ws_cli.cpp:859 call `composer::createNewSong(*opened->store, {a.get("title"), NewSongRoute::Cli}, ...)`; `--title` stays required; output and exit codes unchanged
- [ ] T009 [US1] Studio input: extract `createInputSong(store, title, ids, clock)` in src/cli/studio/studio_core.cpp (~l.1136, declared in studio_core.h) calling `composer::createNewSong(..., NewSongRoute::Cli)`; an untitled file now gives "Untitled song" (was "studio"); the no-input scratch workspace at ~l.1114 is unchanged
- [ ] T010 [US1] GUI test tests/gui/test_new_song_routes.cpp (offscreen, picked up by the gui glob in tests/qt/CMakeLists.txt): in three temporary folders create "Night Drive" through the wizard (`createSong` with a filled draft), the AI window (`AiNewSongWindow::storeChartSong` with a fixture chart string, no provider) and the `midigenesis_ws` binary (QProcess, path from the `MG_WS` environment variable, as tests/composer.cmake:143 does); open each read-only, compare summaries (equal, 3/3); repeat with an empty title (wizard, AI) and a blank `--title " "` (CLI) → "Untitled song" 3/3; AI song's chart is version 2

## Phase 4: User Story 2 - the shared step is the only way (P2)

**Independent test**: `core.composer_new_song` and the route field in `test_new_song_routes`

- [ ] T011 [US2] Qt-free check tests/core_standalone/composer_new_song_check.cpp: title rule (trim, blank → "Untitled song"); summary of a `createNewSong` song; planted extra default track in version 1 → comparison names `first.score` and `first.trackCount` for each of 3 route labels (SC-002); planted direct `WorkspaceService::create` → no `newSong` mark (SC-004); `createInputSong` with an untitled input → "Untitled song" and route "cli" (SC-006); prints "composer_new_song_check: OK"
- [ ] T012 [US2] In tests/gui/test_new_song_routes.cpp assert each route's creation event carries `newSong.route` = wizard / ai_window / cli

## Phase 5: Polish

- [ ] T013 Register in tests/composer.cmake: `mg_test_program(mg_core_tests composer_new_song_check core_standalone/composer_new_song_check.cpp)` linked to mg_studio_cli and mg_mcp (the adherence_baseline_check pattern, tests/adherence.cmake:73-74), `add_test(NAME core.composer_new_song ...)` PASS_REGULAR_EXPRESSION "composer_new_song_check: OK" TIMEOUT 300; inside `if(MIDIGENESIS_BUILD_QT)` `add_test(NAME backlog.cap_0542b.ac01_one_new_song_creation_path COMMAND mg_studio_tests test_new_song_routes)` with the glob test's ENVIRONMENT plus `MG_WS=$<TARGET_FILE:midigenesis_ws>` and TIMEOUT 300 (the MG-1632 pattern in tests/workspace_saving.cmake:266-271); honesty entries in tests/r6/end_user_paths/honesty-reasons.json if the honesty check asks
- [ ] T014 [P] docs/cli/README.md `studio song create`: an input file without a title now gives the song title "Untitled song"
- [ ] T015 Build the needed targets, run the test regex above, fill plan Results in specs/2179-mg-2179-song-workspace-system-create-part-2/plan.md, delete RESUME.md

## Dependencies

T002 → T003 → T004 → T005 → T006/T007 → T010 → T012; T008, T009 after T003; T011 after T004 and T009. Polish last.
Parallel: T006 and T007 (different files) after T005; T008 and T009 [P] after T003; T014 anytime.

## Strategy

MVP is US1 (the AC). US2 adds bypass detection. Split: T005, T006, T007, T010, T012 and the alias registration in T013 are the
GUI part for the studio window slot (new id, plan.md Splits); the rest is this id.
