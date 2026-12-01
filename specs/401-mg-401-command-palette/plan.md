# Implementation Plan: MG-401 Command palette

**Branch**: `worktree-agent-ade5b958be22aaf8b` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free palette model ranks command entries (id, label, menu path, keyboard path, aliases, availability, reason)
for a query: exact label 1000, label prefix 800, word prefix 600, alias exact 550, alias prefix 500, menu path word
prefix 400, in-order letters in the label 100..199 (shorter span wins); ties by menu order. Unavailable entries are
returned after available ones with their reason and `run()` refuses them. A Qt popup (`CommandPalette`, object name
`commandPalette`, line edit `commandPaletteQuery`, list `commandPaletteResults`) is opened by `actionCommandPalette`
(Tools > Command palette..., Ctrl+K) in both shells; entries are built from the MG-527 keyboard action map's
window-scoped bindings (QAction objects) at open time, their enabled/visible state giving availability; Enter triggers
the same QAction (studio2 shell commands registered in the dispatcher are dispatched with source Search).

Core (`include/midigenesis/shell/palette.h`, `src/shell/palette.cpp`, mg_core):
- `struct PaletteEntry {id, label, menuPath, keyPath, aliases, available, reason, order}`;
  `struct PaletteMatch {index, score, field}`; `std::vector<PaletteMatch> searchPalette(entries, query)`;
  `const std::map<std::string, std::vector<std::string>>& paletteAliases()` (>= 30 terms);
  `std::string unavailableReason(id, ...)` helpers; `enum class RunOutcome {Ran, Unavailable, Unknown}`.

Qt:
- `src/gui/command_palette.{h,cpp}`: `CommandPalette` (QFrame popup; keyboard: type, Up/Down, PageUp/PageDown,
  Home/End, Enter, Escape; rows "Label - Menu path - Key" with "Unavailable: reason"; spoken row text; status label
  `commandPaletteStatus` for "No command matches"/refusals); `entriesFor(MainWindow&)`.
- MainWindow: `actionCommandPalette` in Tools (Ctrl+K), keyboard map updated; reasons for undo/redo from the
  document; studio2: dispatcher `isEnabled` for shell commands.

## Technical Context

C++20 MSVC /W4 /WX, Qt 6. Tests: `core.shell_palette` (ranking table, aliases >= 30 terms all keyed to known command
ids from a fixed list, 20 music-term queries -> intended command in the top 3, unavailable after available, empty
query order, no match); `test_command_palette` (both shells: Ctrl+K opens with focus in the field; every window
command present; availability equals action enabled over states (no song / song / undo available / read-only
workspace); keyboard-only run of an available command triggers it exactly once (QSignalSpy on triggered); Enter on an
unavailable command triggers nothing and shows the reason; Escape runs nothing and restores focus; palette not listed
in its own results; spoken names) RUN_SERIAL. `test_keyboard_action_map` reference table updated (keyboard.md row).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| VI Honest claims | Pass (no unavailable command shown as executable) |
| Accessibility | Pass (keyboard-only, spoken rows) |

## Project Structure

```text
include/midigenesis/shell/palette.h, src/shell/palette.cpp
src/gui/command_palette.{h,cpp}, src/gui/mainwindow.{h,cpp}
tests/core_standalone/shell_palette_check.cpp, tests/gui/test_command_palette.cpp, tests/shell.cmake
docs/round3/ux/keyboard.md (actionCommandPalette row), capability-map.md, inventory; docs/round3/research/command-palette.md;
source S725
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
