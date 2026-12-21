# Tasks: No page control takes an Alt letter of the menu bar (MG-3837)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [contracts/menu-letters.md](contracts/menu-letters.md)

## Phase 1: Setup

- [ ] T001 Add `tests/gui/test_menu_letters_free.cpp` and the test `gui.menu_letters_free` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Read the menu letters from the menu bar and remove such a letter from one control's text in `src/gui/focus_traversal.cpp` and `src/gui/focus_traversal.h` (FR-002, FR-003)

## Phase 3: User Story 1 - the menus open (P1)

**Independent test**: Alt with each menu letter on every page and with every dock shown.

- [ ] T003 [US1] Press every menu letter on every page and with every dock shown; name the control that has the letter when a menu stays shut, in `tests/gui/test_menu_letters_free.cpp`
- [ ] T004 [US1] Run the rule when a control of the window or a dock is first shown and before a menu letter is looked up, not for dialogs, in `src/gui/focus_traversal.cpp` (FR-001, FR-004, FR-005)
- [ ] T005 [US1] Alt+D instead of Alt+G in `src/gui/candidate_browser_panel.cpp`, `tests/gui/test_candidate_browser_panel.cpp` (FR-006; the information architecture lists name Alt+G for the Generate menu only, so they stay)

## Phase 4: User Story 2 - the fields stay usable (P1)

**Independent test**: Tab order and spoken names of the section edit panel.

- [ ] T006 [US2] Check Tab order, label field and spoken name of Harmony, Notes and Shorten to bars, a text set later, a button with its own shortcut, a floating dock and a dialog letter in `tests/gui/test_menu_letters_free.cpp`

## Phase 5: Polish

- [ ] T007 Prove both planted faults and restore `src/gui/focus_traversal.cpp` and `src/gui/section_edit_panel.cpp`
- [ ] T008 Run the keyboard, accessibility and panel suites and the governance checks for the new test in `tests/test-audit.tsv`

## Dependencies

T001 and T002 first; T003 and T004 need both; T005 stands alone and can run in parallel; T006 needs T002; T007 and T008 last.
MVP: phases 1 to 3.
