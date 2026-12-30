# Tasks: The Create page uses the Claude account the person chose

**Input**: Design documents from `/specs/4281-mg-4281-create-uses-chosen-account/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/chosen-account.md, quickstart.md

**Tests**: required (FR-008): red first on today's code, through the studio window, invented keys, MOCK only.

**Boxes**: a box is ticked only from a build or test log. Nothing is built before the lead's go.

## Phase 1: Setup

- [X] T001 Register the named tests `backlog.mg_4281.*` in tests/qt/CMakeLists.txt next to the MG-4280 block

## Phase 2: Foundational

- [X] T002 Test window in tests/gui/test_mg4281_create_account.cpp: key file and stored key invented at run time, consent given,
  MOCK adapter that notes only whose key the request carried

## Phase 3: User Story 1 - The Create page bills the account I chose (P1)

**Goal**: every request of the Create page carries the chosen account's key.

**Independent Test**: `ctest -R "^backlog\.mg_4281\.(chosen|first|credential|switch)"`

- [X] T003 [US1] Red tests `chosen_account_used`, `first_account_used`, `credential_manager_choice_used` (control),
  `switch_holds_for_next_request` (also: the limit's count goes on), `region_action_uses_chosen_account` (Vary, Regenerate and
  Revise with AI) in tests/gui/test_mg4281_create_account.cpp
- [X] T004 [US1] `ModelManager` gives a key source that follows the choice ("Credential Manager", "Key file", "Unusable") at every
  send, in src/gui/panels.h and src/gui/panels.cpp
- [X] T005 [US1] `StudioAiConnection::build` uses it in src/gui/ai_connection.cpp

## Phase 4: User Story 2 - An account that cannot be used is refused by name (P1)

**Goal**: nothing is sent; one message names account, file and reason.

**Independent Test**: `ctest -R "^backlog\.mg_4281\.(missing|empty|account_not|removed)"`

- [X] T006 [US2] Red tests `missing_key_file_refused` (with and without a picked account), `empty_key_file_refused`,
  `account_not_in_file_refused`, `unreadable_key_file_refused`,
  `rejected_accounts_refused`, `removed_stored_key_refused` in tests/gui/test_mg4281_create_account.cpp; each also checks that the
  message holds no key and no full path (FR-007)
- [X] T007 [US2] `ModelManager::chosenAccountProblem` names the account, the file by its name and the reason, in src/gui/panels.cpp
- [X] T008 [US2] `build` and the kept API session refuse with it before anything is handed out, in src/gui/ai_connection.cpp

## Phase 5: User Story 3 - A key I just connected is the one that is used (P2)

**Goal**: connecting with a pasted key makes it the choice.

**Independent Test**: `ctest -R "^backlog\.mg_4281\.connect"`

- [X] T009 [US3] Red tests `connect_selects_pasted_key` and `connect_undone_keeps_choice` in tests/gui/test_mg4281_create_account.cpp
- [X] T010 [US3] `applyProfile` stores the choice in src/qt/claude_connect_service.cpp when a key file or an account was set
- [X] T011 [US3] `ModelManager::reloadProviderSettings` applies a changed key file or choice in src/gui/panels.cpp

## Phase 6: Polish

- [X] T012 Planted faults as patches in C:/GIT/MidiGenesis-tmp/spec-handover: planted-4281-other-account.patch,
  planted-4281-silent-fallback.patch; each makes its tests in quickstart.md fail
- [X] T013 Green on the fix: `^backlog\.mg_428[01]\.` and the existing tests of the Create page, the connect dialog, the key file
  panel, spend safety and the verb route (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: all 23 tests of
  the regex, test_ai_song_flow, test_connect_claude_dialog, test_key_file_panel, gui.r6_composer_respects_session_limits and
  test_verb_api_route_follows_limits Passed)

## Dependencies

T001 and T002 come first. Story 1 before story 2 (the refusal hides behind the source). Story 3 needs T004. Red tests of a story
before its code. No task can run in parallel: they share two source files and one test file.

## Implementation Strategy

Stories 1 and 2 together are the smallest delivery: story 1 alone would leave a missing file without a reason. Story 3 follows in
the same change, because without it a freshly pasted key would no longer be used while a key file is loaded.

## Phase 7: Convergence

- [X] T014 Cover the two edge cases without a test (Compose moved on to the next account; the key file is deleted while the studio is
  open) in `rejected_accounts_refused` of tests/gui/test_mg4281_create_account.cpp per Edge Cases (partial) (2026-12-30: gate run
  20261230T071838Z at 28eb1d3d34, test-product.log: backlog.mg_4281.rejected_accounts_refused Passed)
