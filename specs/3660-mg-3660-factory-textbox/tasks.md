# Tasks: Main text box creates a song through Create on every provider (MG-3660)

**Input**: specs/3660-mg-3660-factory-textbox/ (spec.md, plan.md, research.md, data-model.md, contracts/)
**Tests**: required (ledger AC-4, FR-007); stub transports and the scripted mock only.
**Depends on**: MG-3655 on this branch (named verb routes, the API route).

## Phase 1: Foundational

- [ ] T001 Add the unavailable-reason seam `setAiUnavailableReason(std::function<QString(const std::string& route)>)` and the offline button (`simpleOfflineInstead`, "Make an offline song instead", hidden) to src/gui/simple_compose_page.h and src/gui/simple_compose_page.cpp
- [ ] T002 Split the offline path into `createOffline()` (public slot) whose note starts "Made offline (no AI)." in src/gui/simple_compose_page.cpp

## Phase 2: User Story 1 - Create through the chosen AI (P1)

- [ ] T003 [US1] create(): probe, then the chosen route's transport -> the AI create handler with the verbatim sentence; no offline job (both routes) in src/gui/simple_compose_page.cpp
- [ ] T004 [US1] Test row: the API route chosen (named route "api" over a stub) opens the AI verbs panel with Create and the sentence, 0 sends, no offline job in tests/gui/test_simple_mode.cpp

## Phase 3: User Story 2 - Named refusal and explicit offline (P1)

- [ ] T005 [US2] create(): chosen route without a transport refuses `ai.backend.unavailable` naming "Claude Code" or "the Claude API" and the reason, shows the offline button, starts nothing; the button hides on text change and on Create in src/gui/simple_compose_page.cpp
- [ ] T006 [US2] Shell reason supplier: `cli` -> "its program was not found or it is not connected"; `api` -> StudioAiConnection::verbApiUnavailable() in src/gui/studio_shell.cpp
- [ ] T007 [US2] Test rows: CLI chosen and missing -> `ai.backend.unavailable` naming Claude Code, 0 jobs, button visible; the button starts exactly one offline job with the offline note; API chosen without transport names the Claude API; update the existing `aiChosenButMissingRefusesNoOfflineSong` row to the named routes in tests/gui/test_simple_mode.cpp

## Phase 4: User Story 3 - New song from the start screen (P2)

- [ ] T008 [US3] AiNewSongWindow (`aiNewSongWindow`): memory staging workspace + AiVerbPanel (Create, sentence, prepare); on createApplied: folder = parent / proposeFolderName(first six words) with " 2", " 3"... until checkLocation passes, mkpath, attachWorkspace, importChart(chartSourceOf, dialect, writer) on `main`, close; failure keeps the window and shows the reason; Escape closes; one window at a time (setSentence brings it forward) in src/gui/ai_new_song_window.h and src/gui/ai_new_song_window.cpp
- [ ] T009 [US3] Shell handler: with no verbs panel (no song workspace) open or reuse the new-song window; `setNewSongFolder(QString)` (default Documents/MidiGenesis) in src/gui/studio_shell.h and src/gui/studio_shell.cpp
- [ ] T010 [US3] Test row: no song open, API stub chosen -> the window opens, 0 folders; Apply of the mock Create reply -> exactly 1 folder, the document attached, the score has the reply's sections; Close writes nothing; a second Create brings the same window forward (FR-008) in tests/gui/test_simple_mode.cpp

## Phase 5: Polish

- [ ] T011 Build `test_simple_mode`, `test_api_verb_route`, `test_ai_verbs_gui` and run them with `core.api_verb_route` and the touched GUI tests (targeted, test token); FR-006 evidence: the route's open record precedes the reply (core.api_verb_route sendCase)

## Dependencies

T001-T002 -> US1 (T003-T004) -> US2 (T005-T007) -> US3 (T008-T010) -> T011. T006 and T008 touch separate files.

## Implementation strategy

US1 and US2 first (the defect), then the new-song window.
