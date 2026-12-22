# Implementation Plan: MG-2585 Panel help and empty states, second pass

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three studio changes in src/gui/panel_help.cpp and one Qt-free helper. (1) `EmptyKind` (panel_help.h:93) gains `NoSectionNotes` and `NoSession`. `dock:dockSectionEdit` moves from NoNotes to NoSectionNotes: the refresh (panel_help.cpp:330-360) reads the section combo `sectionEditSection` of the panel (SectionEditPanel, section_edit_panel.cpp:30) and calls a new Qt-free `shell::sectionHasContent(const Composition&, int sectionIndex)` beside `songHasContent` (include/midigenesis/shell/song_content.h:14). `tab:dockComposer/session` moves from Never to NoSession: empty when `MainWindow::composerSession()->service()->hasSession()` (mainwindow.h:115, composer_session.h:184) is false; reason only, no action. The refresh also runs on the combo's `currentIndexChanged` and the service's `updated` signal. (2) `PanelHelpHeader::showHelp` (panel_help.cpp:147) replaces `QWhatsThis::showText` with a `PanelHelpView` popup (a QFrame with Qt::Popup) that lists name, help, home, Panels group and keys from `embeddedIaCatalogue().value().find(id)` (ia_catalogue.h:60, 77), panel then tab; it records `QApplication::focusWidget()` on open and restores it on Escape. Home text: `IaItem::current` when non-empty, else words for `homeType`/`homeTarget`; Panels group: the group's name from `IaCatalogue::panelsGroups`. (3) Tests: new slots in tests/gui/test_panel_help.cpp for the empty section, help view, Session tab, Jobs and rendered Library, registered as backlog.r8_312.ac0N.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets; the section helper is mg_core (Qt-free)
**Primary Dependencies**: `EmptyRule`/`emptyRules()` (panel_help.cpp:195-240), the per-dock refresh (330-360), `songHasNotes` (293), `PanelHelpHeader` (panel_help.h), `IaItem` fields keys/homeType/homeTarget/panelsGroup/current (ia_catalogue.h:14-30), `IaCatalogue::panelsGroups` (54), `ComposerSessionService::hasSession` (composer_session.h:184), the section combo of SectionEditPanel
**Testing**: test_panel_help (its own Qt test target, tests/shell.cmake:196-198, TIMEOUT 300, offscreen) with new slots; `core.shell_simple` (tests/core_standalone/shell_simple_check.cpp, which already checks songHasContent) extended with sectionHasContent cases
**Constraints**: no catalogue text change; no new shortcut; every other panel's empty state unchanged; one help view at a time
**Scale/Scope**: about 3.5 h; split 2585a (US1, US3, US4) / 2585b (US2)

## Constitution Check

- Qt-free core: sectionHasContent in mg_core: PASS
- Accessibility: help view with accessible name, text in words, Escape focus return, keyboard reach by Tab: PASS
- No menu or shortcut change (keyboard.md untouched): PASS
- Offline: no provider in tests: PASS
Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/shell/song_content.h, src/shell/song_content.cpp   # sectionHasContent
src/gui/panel_help.h, src/gui/panel_help.cpp                           # kinds, rules, refresh, PanelHelpView
tests/gui/test_panel_help.cpp                                          # new slots
tests/shell.cmake                                                      # backlog.r8_312.* registrations
```

**Structure Decision**: all in the existing panel help files; the help view is a private class of panel_help.cpp.

## Complexity Tracking

None.
