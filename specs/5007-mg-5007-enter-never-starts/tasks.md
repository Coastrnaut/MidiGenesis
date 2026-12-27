# Tasks: Enter in a window starts, allows, deletes and stops nothing

**Input**: Design documents from `specs/5007-mg-5007-enter-never-starts/`

**Tests**: asked for by the spec (SC-004). A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Read every window of the program and how Enter reaches its buttons (research.md D1), in src/gui

## Phase 2: Foundational

- [ ] T002 Collect the fields of a window that take the keyboard, for all tests of this feature, in tests/gui/test_safe_questions.cpp

## Phase 3: User Story 1 - Enter sends nothing (P1)

**Goal**: only a deliberate press starts paid work. **Independent test**: `enterInAFieldOfCompose`, `enterInTheSendWindow`.

- [ ] T003 [US1] Test Enter in every field of Generate > Compose and on OK, with consent given for good, then the space key (US1.1, SC-002) in tests/gui/test_safe_questions.cpp
- [ ] T004 [US1] Start no composition that asks an AI by Enter, and say so on OK (FR-001) in src/gui/panels.h and src/gui/panels.cpp
- [ ] T005 [US1] Test Enter in the window before a Claude Code send (FR-002, US1.2) in tests/gui/test_safe_questions.cpp

## Phase 4: User Story 2 - Enter allows, deletes and changes nothing by surprise (P1)

**Goal**: no key, candidate or extension changes. **Independent test**: `enterPressesNoButton`, `enterInTheExtensionsWindow`, `enterInTheStorageWindow`, `enterInTheKeysWindow`.

- [ ] T006 [P] [US2] Press no button of the settings window by Enter, with its test (FR-003, US2.1) in src/gui/settings_window.h, src/gui/settings_window.cpp, src/gui/ai_settings_page.cpp and tests/gui/test_settings_window.cpp
- [ ] T007 [US2] Preset no button of the Extensions window, with its test (FR-004, US2.2) in src/gui/panels.cpp and tests/gui/test_safe_questions.cpp
- [ ] T008 [US2] Test Enter in every field of the storage window while a removal is previewed (FR-005, US2.3) in tests/gui/test_safe_questions.cpp
- [ ] T009 [US2] Test Enter in every field of the keys window over a stand-in for the key store (FR-005, FR-008, US2.4) in tests/gui/test_safe_questions.cpp

## Phase 5: User Story 3 - A new window can't slip in unseen (P2)

**Goal**: list and source agree. **Independent test**: `everyDialogHasARow`.

- [ ] T010 [US3] Hold the list of windows, "one row per class (and per file with plain windows) in the source, and no row without one" (FR-006, US3.1), in tests/gui/test_safe_questions.cpp
- [ ] T011 [US3] Compare each reason "no button is preset" with the file that builds the window (FR-007, US3.2) in tests/gui/test_safe_questions.cpp

## Phase 6: Polish

- [ ] T012 Build `mg_studio_tests` and the fake Claude Code program, and run the tests of specs/5007-mg-5007-enter-never-starts/quickstart.md offscreen
- [ ] T013 Run each planted fault of specs/5007-mg-5007-enter-never-starts/quickstart.md and see its named test turn red (SC-004); the patch files stay outside the repository

## Dependencies

T001 and T002 come first. T003, T005 and T007 to T011 share one file and are done in order. T012 needs all of them, T013 needs T012.

## Parallel example

T006 touches other files than the rest and can be done beside them.

## Strategy

User Story 1 alone is a useful first step: it guards money. User Story 2 guards what can't be brought back, User Story 3 what is written later.
