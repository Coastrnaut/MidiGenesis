# Implementation Plan: The piano roll's guide and drum keys appear in the keyboard lists

**Branch**: `feat/b1000-studio-edit-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The Keyboard reference already builds its fixed rows from one list (`fixedKeyRows`, MG-538). Three rows join that list and the
"Layered piano roll" table of keyboard.md. The Keyboard shortcuts dialog (MG-527) appends the same fixed rows after its
changeable bindings, read-only.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Primary Dependencies**: `KeyActionMap`, `KeyboardShortcutsDialog` (src/gui/keymap.*), `fixedKeyRows` (src/gui/shortcut_help.*)
**Storage**: none; user key overrides are unchanged
**Testing**: Qt test slot `rollKeysListed` in tests/gui/test_keyboard_action_map.cpp, registered as `gui.keymap_lists_roll_keys`;
the existing slots `shortcutsDialog` (row count) and `rollRowsMatchKeyboardDoc` (15 rows) follow the new count
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: desktop application (GUI layer only)
**Performance Goals**: N/A
**Constraints**: mg_core untouched; the roll's key handling unchanged
**Scale/Scope**: 3 rows, 2 source files, 1 document table, 3 test changes

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: no core file changes. Offline: nothing is sent. Accessibility: rows are plain table text with names.

No violation to justify.

## Project Structure

```text
src/gui/shortcut_help.cpp                           three rows in fixedKeyRows
src/gui/keymap.cpp                                  the dialog appends the fixed rows, read-only
docs/lab/engineering/rounds/round3/ux/keyboard.md   three rows in "Layered piano roll"
tests/gui/test_keyboard_action_map.cpp              rollKeysListed; shortcutsDialog row count
tests/gui/test_shortcut_help.cpp                    15 piano roll rows
tests/qt/CMakeLists.txt, tests/test-audit.tsv       one registration
```

**Structure Decision**: the dialog reads `fixedKeyRows()` so that the dialog, the reference and the document cannot drift.
keymap.cpp then includes shortcut_help.h, which already includes keymap.h only by forward declaration.

## Complexity Tracking

None.
