# Implementation Plan: No page control takes an Alt letter of the menu bar (MG-3837)

**Branch**: `feat/g-guard-default` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The window already has one object that looks at every control when it is first shown (it sets Tab keys and label names). It gets one more
rule: an access letter that a menu uses is removed from the control's text. The rule runs again when Alt and a menu letter are pressed,
before the key is looked up, so later texts are covered. The candidate browser's own shortcut moves from Alt+G to Alt+D.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: Qt 6 Widgets
**Storage**: N/A
**Testing**: CTest `gui.menu_letters_free` (offscreen), and the existing keyboard and accessibility suites
**Target Platform**: Windows and Linux; on macOS there are no access letters
**Project Type**: desktop application
**Performance Goals**: the sweep runs at start and on Alt with a menu letter only, not on other keys
**Constraints**: no change of tab order, names or dialogs
**Scale/Scope**: about 560 texts with a letter, 7 menus

## Constitution Check

- I Native toolchains: C++20, Qt 6, CMake. Pass.
- II Local, offline core: only `src/gui` changes; the core stays free of Qt. Pass.
- Accessibility of the studio: the change serves it; names and Tab order are tested. Pass.
- After the design: unchanged, pass.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `contracts/menu-letters.md`, `quickstart.md`, `tasks.md`, `checklists/`

### Source Code (repository root)

- `src/gui/focus_traversal.h`, `src/gui/focus_traversal.cpp`: the rule
- `src/gui/candidate_browser_panel.cpp`: Alt+D
- `tests/gui/test_menu_letters_free.cpp`, `tests/qt/CMakeLists.txt`: the test
- `tests/gui/test_candidate_browser_panel.cpp`, `resources/ux/ia-catalogue.json` and the generated panel lists: the new key

**Structure Decision**: extend the existing window-wide helper; no new class.

## Complexity Tracking

No violation.
