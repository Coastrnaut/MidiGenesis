# Tasks: MG-601 Settings consolidation

**Input**: plan.md, spec.md, data-model.md, contracts/settings-window.md. **Tests**: required (test-first).

## Phase 1: Setup

- [X] T001 Register core.shell_settings and test_settings_window in tests/round4_workspace.cmake

## Phase 2: Foundational (Qt-free table)

- [X] T002 Write failing tests/core_standalone/shell_settings_check.cpp: five sections in order; "description at most 200 characters"; "Toggle/Command: exactly one target command; Choice: at least two"; every catalogue Settings item (28) served by exactly one entry in its catalogue section; no entry serves an item homed elsewhere; per-section counts AI 10, Audio and MIDI 5, Appearance 6, Keyboard 2, Advanced 5; search by label, keyword and section name, case-insensitive, all words, empty query finds nothing
- [X] T003 Write failing tests/gui/test_settings_window.cpp (install and Ctrl+,, catalogue reachability, bindings, search with Enter, AI page one path, accessibility); record red logs in .autonomy/evidence/MG-601/
- [X] T004 Implement include/midigenesis/shell/settings_catalog.h and src/shell/settings_catalog.cpp

## Phase 3: User Story 1 - one place (P1)

- [X] T005 [US1] Implement SettingsWindow (sections, entry rows, toggles, choices, command buttons, lazy pages) in src/gui/settings_window.h/.cpp
- [X] T006 [US1] Implement installSettingsWindow and settingsWindowFor (Tools > Settings..., Ctrl+, "actionSettings") in src/gui/settings_window.cpp; call it from MainWindow after buildMenus in src/gui/mainwindow.cpp; add the public settingsFile() accessor in src/gui/mainwindow.h

## Phase 4: User Story 2 - search (P1)

- [X] T007 [US2] Implement the search field (Ctrl+F), results with section names, "No setting matches" line and Enter to open in src/gui/settings_window.cpp

## Phase 5: User Story 3 - AI section (P1)

- [X] T008 [US3] Add AiConnectionWiring::createAiSettingsPage and route openAiSettings to Settings > AI when installed in src/gui/ai_connection_wiring.h/.cpp
- [X] T009 [US3] Page factories: AI settings page, provider parameters panel, providers moved in from dockProviders with a placeholder (classic: links to Models and Provider studio), role settings link, sound settings link in src/gui/settings_window.cpp

## Phase 6: User Story 4 - menu and window agree (P2)

- [X] T010 [US4] Command binding refresh on QAction changed/toggled; disabled command disables control; radio texts from the commands in src/gui/settings_window.cpp

## Phase 7: Polish

- [X] T011 Catalogue the new action and window: action:actionSettings and dialog:SettingsWindow in docs/round4/ux/ia-catalogue.json; re-render docs/round4/ux/ia-catalogue.md with scripts/ia_catalogue_check.py --write-md
- [X] T012 Add the settings_window.cpp dynamic name families to scripts/ux_gui_inventory.py
- [X] T013 Release build, core Release build, targeted tests (core.shell_settings, test_settings_window, test_ai_connection_wiring, test_ai_settings_page, test_review_hub) and governance/docs; logs in .autonomy/evidence/MG-601/

## Dependencies

T001 → T002/T003 (tests first) → T004 → US1 → US2/US3/US4 → polish.

## MVP

US1 + US2.

## Phase 8: Convergence

- [X] T014 Give every Choice radio button the entry's accessible description in src/gui/settings_window.cpp and assert accessible name and description of every bound control in tests/gui/test_settings_window.cpp per FR-010 (partial)
