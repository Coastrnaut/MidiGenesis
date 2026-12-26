# Tasks: Results and limits of the AI windows are announced

**Input**: Design documents from `specs/4866-mg-4866-ai-results-announced/`

**Tests**: asked for by SC-004; each acceptance point has a test and a planted fault.

A task is ticked only from a build or test log. Written code isn't enough.

## Phase 1: Setup

- [ ] T001 Register `test_ai_results_announced` for the fake Claude Code program and the source path, and link it with `Qt6::GuiPrivate`, in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 One function that announces a window's own words, from the window in use when the source is hidden, or from the first visible window when another program is in front, in src/gui/accessible_alerts.h and src/gui/accessible_alerts.cpp; the alert center uses it (FR-001, FR-008)

## Phase 3: User Story 1 - A result is spoken (P1)

**Goal**: one announcement for each result of the four windows. **Independent Test**: `aiPanel`, `aiPanelCannotApply`, `briefPart`, `briefPartOffline`, `batchWindow`, `sendWindowRefuses`, `failedAction`.

- [ ] T003 [US1] Tests of the AI panel and the brief part for an answer, a failure, the cost limit, a stop by the person with and without an unsaved answer, a stop by a setting, a Send that does nothing, a refused Apply and the offline song (US1.1, US1.2, US1.6 to US1.8, FR-003) in tests/gui/test_ai_results_announced.cpp
- [ ] T004 [US1] Tests of the batch window with a pilot without songs and a Stop between two steps, of the Claude Code send window, of Regenerate and of a partly refused Vary (US1.3 to US1.5, US1.9 to US1.11), and of a hidden batch window and another program in front (Edge Cases), in tests/gui/test_ai_results_announced.cpp
- [ ] T005 [P] [US1] Announce the results and refusals of the AI panel, Apply included, in src/gui/ai_verb_panel.cpp
- [ ] T006 [P] [US1] Announce those of the brief part, Apply and the offline song included; a send that the person stopped doesn't interrupt, in src/gui/brief_editor.h and src/gui/brief_editor.cpp
- [ ] T007 [P] [US1] Announce the end of each step of the batch window, count the pilot songs that didn't arrive, and say what Stop did between two steps, in src/gui/factory_ask_view.h and src/gui/factory_ask_view.cpp
- [ ] T008 [P] [US1] Announce refusals and "Claude Code is still working" in src/gui/cli_send_preview.h and src/gui/cli_send_preview.cpp
- [ ] T009 [P] [US1] Announce what wasn't created, stored or listed in src/gui/context_action_dialog.cpp, and say that candidates wait only when all answers were stored, in src/gui/context_ai_actions.cpp (FR-004)

## Phase 4: User Story 2 - A refusal of the composer session is spoken (P2)

**Goal**: every refusal interrupts, whatever its words, and is said once. **Independent Test**: `composerRefusal`, `composerRefusalBeforeOtherWords`, `refusedAndManual`, `restoredRefusal`.

- [ ] T010 [US2] Test two refusals with the same words, a refresh that says nothing, and a refusal in front of the session's line (US2.1, US2.2, Edge Cases) in tests/gui/test_ai_results_announced.cpp; a refused AI change in a running and a restored session, and a second rejection (US2.1, US2.3) in tests/gui/test_ai_change_announcement.cpp
- [ ] T011 [US2] Mark, keep and count refusals in src/gui/composer_session.h and src/gui/composer_session.cpp ("grows by 1 with each refusal except a refused AI change; never falls"), and announce by that mark in src/gui/accessible_alerts.cpp and src/gui/mainwindow.cpp (FR-005)

## Phase 5: User Story 3 - The status bar shows a reached cost limit (P2)

**Goal**: the note stands beside the true state and goes in time. **Independent Test**: `limitIsNotedAndGoes`.

- [ ] T012 [US3] Test with a connected local AI: the note, its unchanged state, no announcement by the bar, 0 requests; then the note goes after a higher limit and after a request with room (US3.1 to US3.3) in tests/gui/test_verb_api_route_follows_limits.cpp
- [ ] T013 [US3] Hand each send's "no room" or "had room" to the status bar in src/gui/api_verb_transport.h, src/gui/api_verb_transport.cpp, src/gui/ai_connection_wiring.h and src/gui/ai_connection_wiring.cpp; take the note back with the panel's session in src/gui/ai_connection.h and src/gui/ai_connection.cpp; show it in src/gui/connection_status_indicator.h and src/gui/connection_status_indicator.cpp (FR-006)

## Phase 6: User Story 4 - Alt+R rejects or is harmless (P2)

**Goal**: one meaning. **Independent Test**: `altRNeverSpends`.

- [ ] T014 [US4] Test every written key and underlined letter R against a list of looked-at words (US4.1 to US4.4) in tests/gui/test_ai_results_announced.cpp, and the pressed key in tests/gui/test_candidate_decisions_panel.cpp
- [ ] T015 [P] [US4] Give the keys of contracts/announcements.md in src/gui/candidate_decisions_panel.cpp, src/gui/queue_controls_panel.cpp, src/gui/generator_browser.cpp, src/gui/factory_run_page.cpp, src/gui/factory_ask_view.cpp, src/gui/session_controls_bar.cpp, src/gui/energy_curve_panel.cpp, src/gui/export_assistant_dialog.cpp, src/gui/private_marks_panel.cpp and src/gui/storage_dialog.cpp (FR-007)
- [ ] T016 [US4] Name the new keys in docs/cli/README.md, docs/guides/engines.md and resources/ux/ia-catalogue.json, with its checksum in resources/MANIFEST.json

## Phase 7: Polish

- [ ] T017 Release build of the touched targets, with the log named in the final report, for tests/gui/test_ai_results_announced.cpp and the sources above
- [ ] T018 Test run of specs/4866-mg-4866-ai-results-announced/quickstart.md, with the log named in the final report
- [ ] T019 Each planted fault of specs/4866-mg-4866-ai-results-announced/quickstart.md seen red (SC-004); the patch files stay outside the repository
- [ ] T020 Regenerate tests/resources/generated/engineering/rounds/round4/panel-reference.md in a last commit of its own

## Dependencies & Execution Order

T001 and T002 come first. Then the stories in any order; US1's windows are separate files. T003, T004, T010 and T014 share one file and run
in order. T017 to T020 come last, in this order.

## Parallel Example

T005 to T009 touch different files and can run side by side.

## Implementation Strategy

User Story 1 with T002 is the smallest useful part. The other stories add to it without changing it.
