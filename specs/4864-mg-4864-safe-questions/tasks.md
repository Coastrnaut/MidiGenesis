# Tasks: Enter and Escape never spend, delete, stop paid work or give consent

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/question-list.md, quickstart.md

**Tests**: asked for by the feature; the test is written before the repairs are judged. A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Register `test_safe_questions` with the fake Claude Code program and the source folder in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Write the five answers (Enter, Escape, close button, No, Yes) on the real modal window and the stand-in that counts as paid in tests/gui/test_safe_questions.cpp

## Phase 3: User Story 1 - A key pressed by habit costs nothing and gives no consent (P1)

**Goal**: only the accepting answer sends or allows. **Independent test**: the send and consent cases of `test_safe_questions`.

- [ ] T003 [US1] Test the imported-song question in the AI panel, the composer session and an AI action (FR-006, US1.1) in tests/gui/test_safe_questions.cpp
- [ ] T004 [US1] Test the offer of Claude after a local failure (US1.2) in tests/gui/test_safe_questions.cpp
- [ ] T005 [US1] Test both paid consent boxes (US1.3) in tests/gui/test_safe_questions.cpp
- [ ] T006 [US1] Test the consent dialog in its three places (FR-008, US1.4) in tests/gui/test_safe_questions.cpp
- [ ] T007 [US1] Test "Answer lost", the repair question and the rerun of an uncertain cell (US1.5 to US1.7) in tests/gui/test_safe_questions.cpp
- [ ] T008 [P] [US1] Preset Cancel in "Answer lost" and No in "Start a new composer session" (FR-002, FR-005) in src/gui/composer_session.cpp
- [ ] T009 [P] [US1] Preset No in "Send a repair request?" (FR-002) in src/gui/brief_editor.cpp

## Phase 4: User Story 2 - A key pressed by habit deletes and stops nothing (P1)

**Goal**: only the accepting answer deletes or stops. **Independent test**: the delete and stop cases of `test_safe_questions` and `test_keys_panel`.

- [ ] T010 [US2] Test removing candidates, erasing a request, the Delete key on a Claude key, closing during a run and the held reject key (US2.1 to US2.5) in tests/gui/test_safe_questions.cpp
- [ ] T011 [P] [US2] Preset No in "Remove candidates" (FR-002) in src/gui/storage_dialog.cpp
- [ ] T012 [P] [US2] Preset No in "Delete this request?" (FR-002) in src/gui/prompt_history_panel.cpp
- [ ] T013 [P] [US2] Preset No in "A factory run is going" (FR-002) in src/gui/factory_run_page.cpp
- [ ] T014 [P] [US2] Ask before a Claude key is removed, "Keep the key" preset (FR-003) in src/gui/keys_panel.cpp, src/gui/keys_panel.h and tests/cli/studio/keys/test_keys_panel.cpp
- [ ] T015 [P] [US2] No key repeat for decision keys (FR-004) in src/gui/approval_inbox_panel.cpp and src/gui/candidate_decisions_panel.cpp
- [ ] T016 [P] [US2] Preset No in "Restore version", "Promote candidate", "Replace the brief?" and "Delete composition" (FR-005) in src/gui/mainwindow.cpp, src/gui/template_panel.cpp and src/gui/panels.cpp

## Phase 5: User Story 3 - A new question cannot slip in unseen (P2)

**Goal**: list and source agree. **Independent test**: `listMatchesSource`, `test_private_routes`.

- [ ] T017 [US3] Write the list of every question box and its comparison with the source, harmless presets included (FR-001, FR-007, US3.1 to US3.3) in tests/gui/test_safe_questions.cpp
- [ ] T018 [P] [US3] Count the records that requests write and show that the count rises without the mark (FR-009, US3.4) in tests/gui/test_private_routes.cpp

## Phase 6: Polish

- [ ] T019 Build `mg_studio_tests` and `mg_core_tests`, run `safe_questions|private_routes|keys_panel` offscreen as in specs/4864-mg-4864-safe-questions/quickstart.md, with no real provider (FR-011)
- [ ] T020 Run each planted fault of specs/4864-mg-4864-safe-questions/quickstart.md and see its named test turn red (SC-005); the patch files stay outside the repository
- [ ] T021 Run the tests of the touched areas, and check that no consent wording changed (FR-010) in src/gui
- [ ] T022 Name the findings that were harmless on the real box for the report, from the log of T020

## Phase 7: Added after the first review

- [ ] T023 [US1] Test the factory's Ask window, the resume choice and the offer of a model on this computer (FR-012, US1.8 to US1.10) in tests/gui/test_safe_questions.cpp
- [ ] T024 [P] [US1] Preset Cancel in the offer of a model on this computer (FR-012) in src/gui/ai_connection.cpp
- [ ] T025 [US1] Test "Send again" and a role's consent (FR-001) in tests/gui/test_safe_questions.cpp
- [ ] T026 [US2] Test an answer that would be lost, "Delete the reply" and "Cancel run" (FR-001) in tests/gui/test_safe_questions.cpp
- [ ] T027 [US2] Test a held approve key and a held decision key of a candidate (FR-004) in tests/gui/test_safe_questions.cpp
- [ ] T028 [P] [US1] Never make Send the button that Enter presses in the New song with AI window (FR-013) in src/gui/ai_verb_panel.cpp and src/gui/brief_editor.cpp
- [ ] T029 [US1] Test Enter in the number fields of Regenerate, Vary and Revise (FR-013, US1.11) in tests/gui/test_safe_questions.cpp
- [ ] T030 [P] [US1] Preset no button in Regenerate, Vary and Revise (FR-013) in src/gui/context_action_dialog.cpp
- [ ] T031 [US1] Test Enter in every field, on "Send" and on "Send once" of the real New song with AI window (US1.12) in tests/gui/test_safe_questions.cpp
- [ ] T032 [US1] Test Enter in every field of Generate > Compose with consent given (US1.13) in tests/gui/test_safe_questions.cpp
- [ ] T033 [P] [US1] Start no composition that asks an AI by Enter (FR-014) in src/gui/panels.h and src/gui/panels.cpp
- [ ] T034 [US1] Test Enter in the window before a Claude Code send (US1.14) in tests/gui/test_safe_questions.cpp
- [ ] T035 [P] [US1] Press no button of the settings window by Enter, with its test (FR-015, US1.15) in src/gui/settings_window.cpp, src/gui/ai_settings_page.cpp and tests/gui/test_settings_window.cpp
- [ ] T036 [US3] Hold a list of every dialog and compare it with the source (FR-016) in tests/gui/test_safe_questions.cpp
- [ ] T037 [P] [US1] Name only the space key on macOS (FR-013) in src/gui/context_action_dialog.cpp
- [ ] T038 [US1] Turn no extension on by Enter, with its test (FR-017, US1.16) in src/gui/panels.cpp and tests/gui/test_safe_questions.cpp

## Dependencies

T001 and T002 come first. T003 to T007, T010 and T017 share one file and are done in order. T008, T009, T011 to T016 and T018 touch different
files and can be done side by side. T023 to T038 come before T019, which needs all of them; T020 to T022 need T019.

## Strategy

User Story 1 alone is a useful first step: nothing is sent or allowed by habit. User Stories 2 and 3 follow in the same build.
