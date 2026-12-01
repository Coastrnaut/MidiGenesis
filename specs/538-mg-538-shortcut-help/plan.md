# Implementation Plan: MG-538 Shortcut help

**Branch**: worktree branch (spec dir `538-mg-538-shortcut-help`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Coordination**: new files `src/gui/shortcut_help.{h,cpp}`; a few lines in `mainwindow.{h,cpp}` (Help menu entry,
dialog pointer, hints on bindingsChanged). `keymap.{h,cpp}` (MG-527) is read through its public API only.

## Summary

1. **`shortcut_help.h/.cpp`**:
   - `KeyReferenceRow {section, command, keys, path, id}`; `fixedKeyRows()` (12 piano-roll rows with the exact text of
     keyboard.md's "Layered piano roll" table, plus 3 focus rows); `keyReferenceRows(map)`: every binding
     (`key.toString(QKeySequence::NativeText)`) then the fixed rows; `matchesQuery(row, query)`.
   - `applyShortcutHints(map)`: tooltip "<name> (<key>)" on QAction targets whose tooltip is the default or an earlier
     hint (property `mgShortcutHint`); plain name when the key is cleared.
   - `KeyboardReferenceDialog` (object names `keyboardReferenceDialog`, `keyboardReferenceSearch`,
     `keyboardReferenceTable`, `keyboardReferenceCount`): search field with buddy label, 4-column table (Section,
     Command, Keys, Menu path), count label, Close; refreshes on `KeyActionMap::bindingsChanged`.
2. **MainWindow**: Help > &Keyboard reference (`actionKeyboardReference`, F1) shows a non-modal dialog (created once);
   `keyboardReference()` accessor; `applyShortcutHints` after the keymap loads and on every `bindingsChanged`.
3. **Docs**: keyboard.md binding row (`actionKeyboardReference`, F1, Alt+H, K) and paragraph; capability map rows;
   inventory regenerated; research note; source S715 (Microsoft keyboard accelerators tooltip guidance) or reuse S491.

## Technical Context

C++20, MSVC /W4 /WX, Qt 6 Widgets; test `test_shortcut_help` (RUN_SERIAL) loads `qtbase_de.qm` from
`QLibraryInfo::path(TranslationsPath)` for the locale check.

## Constitution Check

II pass (GUI only). V: red phase. VI: Qt-rendered key names are compared; no claim about how a person finds keys.

## Test design

- Rows: one per live binding with keys == native text, plus 15 fixed rows; ids unique.
- keyboard.md "Layered piano roll" table rows == fixed piano-roll rows (operation and keys).
- Search "save": every shown row matches; "zzzz": 0 shown; count text "0 of N commands shown".
- Remap actionAbout to Ctrl+Shift+F12: reference row and tooltip updated; clear: tooltip plain.
- German translation: actionSave row keys contain "Strg"; equal to native text.
- F1 opens the non-modal dialog; focus moves into the search field; Esc closes.
