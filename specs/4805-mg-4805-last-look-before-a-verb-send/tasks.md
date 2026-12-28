# Tasks: One last look before a paid AI verb is sent

**Input**: Design documents from `/specs/4805-mg-4805-last-look-before-a-verb-send/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/last-look.md; MG-4740 and MG-4749 joined

## Phase 1: Setup

- [x] T001 Merge the MG-4740 branch (with MG-4749) into the working branch, unchanged

## Phase 2: Foundational

- [x] T002 Give the verb request its last look and the code `ai.verb.stopped` in include/midigenesis/ai/verbs.h

## Phase 3: User Story 1 - Stop means stop (P1)

**Goal**: a Stop or Cancel before the send prevents it. **Independent test**: `stop_during_program_check`, `cancel_before_api_send`

- [x] T003 [US1] Remember a Stop from Send to the start of Claude Code and look at it after the program check and before the call is counted, in src/qt/cli_studio_route.cpp and src/gui/cli_send_preview.cpp (FR-002, FR-004, FR-006)
- [x] T004 [US1] Ask the last look before the reservation and hand it to the connection in src/ai/api_verb_route.cpp and src/gui/api_verb_transport.cpp (FR-001, FR-003, FR-004)
- [x] T005 [US1] Give both panels a Cancel mark per send in src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp (FR-003, FR-006)
- [x] T006 [P] [US1] Write the tests for Stop, Cancel and the next send in tests/gui/test_mg4805_last_look.cpp (SC-001, SC-002)

## Phase 4: User Story 2 - Nothing is paid for a song that changed (P1)

**Goal**: the song is compared after the last question. **Independent test**: `song_changed_behind_consent`, `song_changed_behind_preview`

- [x] T007 [US2] Answer the last look with the look of MG-4740 and show its reason in src/gui/ai_verb_panel.cpp (FR-005, FR-007)
- [x] T008 [US2] Ask it before the Claude Code preview opens and before the start in src/gui/cli_verb_transport.cpp (FR-001)
- [x] T009 [US2] Write the tests for a changed song, a lock, edits that are not stored, a closed window and the wait in tests/gui/test_mg4805_last_look.cpp: song_changed_behind_consent, song_changed_behind_preview, lock_set_behind_consent, edits_not_stored, window_closed_during_look, look_after_the_wait (SC-001, FR-005, FR-008)

## Phase 5: Polish

- [x] T012 [US1] Release the reservation of a Cancel that the connection answers before anything left, in src/ai/api_verb_route.cpp; test cancel_during_the_wait (FR-004)
- [x] T013 [US1] Test stop_at_the_last_look in tests/gui/test_mg4805_last_look.cpp (FR-002)
- [x] T014 [US1] Take the last look before Offline, the consent, the settings and the counter are read in src/qt/cli_studio_route.cpp, so a change made while it waits counts and stays; test settings_changed_during_look (FR-001, FR-002)
- [x] T010 Build; run `^backlog\.mg_4805\.` and the tests of the touched areas. Logs (C:/GIT/MidiGenesis-tmp/w-4749/logs): test-green454.log, test-join3.log.
- [x] T011 Plant each of the six faults, see its tests red, restore (SC-003)

## Dependencies & Execution Order

T001, T002, then US1 and US2; US2 uses the hook of T004. T006 can be written beside T003 to T005.

## Implementation Strategy

US1 first; both stories join together because they share one hook.
