# Implementation Plan: MG-601 Settings consolidation

**Branch**: `601-mg-601-settings-consolidation` (agent worktree branch) | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free table `mg::shell::settings` (sections, entries with kind, label, description, keywords, target commands or
page, catalogue items) plus a case-insensitive all-words search. A Qt `SettingsWindow` (non-modal dialog) renders it:
section list, search field and results, entry rows. Toggle and choice entries are check boxes and radio buttons bound
to the window's existing checkable commands (theme, text size, reduced motion, external MIDI); command entries run the
existing commands that open their dialogs (MIDI devices, keyboard shortcuts, extensions, storage, transcripts); page
entries are created through factories when their section is first shown (MG-591 AI settings page, MG-588 provider
parameters panel, the AI providers dock content moved in, role-settings and sound-settings links).
`installSettingsWindow(MainWindow*)`, called once from `MainWindow` after the menus, adds Tools > Settings... (Ctrl+,).
`AiConnectionWiring::openAiSettings` opens Settings > AI when a Settings window is installed and returns its page
(`createAiSettingsPage` builds the page with the wiring's seams), so there is one AI settings path.

## Technical Context

**Language/Version**: C++20, MSVC, /W4 /WX

**Primary Dependencies**: Qt 6 Widgets (gui); mg_core `mg::shell::settings`; `mg::Json` in the core check

**Storage**: none new (settings keep their existing stores)

**Testing**: `core.shell_settings` (every preset, catalogue as oracle); QtTest `test_settings_window` (offscreen,
scripted local detection, no provider contact)

**Target Platform**: Windows x64

**Project Type**: desktop application

**Performance Goals**: none (no benchmark)

**Constraints**: core Qt-free; no network objects; disjoint files except one install line in mainwindow.cpp, a public
`settingsFile()` accessor in mainwindow.h, the AI wiring seam, the catalogue items for the new action and window

**Scale/Scope**: 5 sections, 14 entries, 28 catalogue items

## Constitution Check

- I Native toolchain: PASS. II Qt-free core and offline: table in mg_core; opening contacts nothing (the AI page's
  MG-591 detection runs only when the AI section is shown). PASS. III No duplicate logic: controls run the existing
  commands. PASS. V Test-first: red logs before implementation. PASS (planned). VI Honest claims: automated checks only.
  PASS. VII Privacy: no credential in the window; the AI page keeps the Credential Manager. PASS.

## Project Structure

```text
include/midigenesis/shell/settings_catalog.h, src/shell/settings_catalog.cpp
src/gui/settings_window.h, src/gui/settings_window.cpp     # window + installSettingsWindow
src/gui/ai_connection_wiring.h/.cpp                        # createAiSettingsPage, openAiSettings -> Settings > AI
src/gui/mainwindow.h/.cpp                                  # settingsFile() accessor; install call after buildMenus
docs/round4/ux/ia-catalogue.json (+ rendered .md)          # action:actionSettings, dialog:SettingsWindow items
scripts/ux_gui_inventory.py                                # settings_window.cpp dynamic name families
tests/core_standalone/shell_settings_check.cpp, tests/gui/test_settings_window.cpp, tests/round4_workspace.cmake
```

## Complexity Tracking

None.
