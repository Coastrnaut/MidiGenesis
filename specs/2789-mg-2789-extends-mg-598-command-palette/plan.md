# Implementation Plan: MG-2789 Command palette history, focus on open, real panel opening

**Branch**: `feat/r7-g004-studio-cli` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2789-mg-2789-extends-mg-598-command-palette/spec.md`

## Summary

Add a Qt-free palette history (recent ids, use counts, text encoding, history-aware ranking) to the MG-401/MG-598 palette
search in mg_core; the studio's CommandPalette loads it from the window's per-user settings at open, ranks with it, and
records and stores it only when an entry actually runs. After a panel entry opens its panel, focus moves into that panel.
New tests prove AC-1, AC-2 and AC-4/5; AC-3 is proven by named registrations of existing MG-538/MG-527 test cases.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), Qt 6 Widgets for the studio only
**Primary Dependencies**: mg_core (Qt-free) `mg::shell` palette; QtWidgets/QtTest for the studio
**Storage**: the window's per-user QSettings file (`MainWindow::settingsFile()`), key `palette/history`
**Testing**: CTest; Qt-free `mg_core_tests shell_palette_check` (core.shell_palette) plus a new case program; `mg_studio_tests test_command_palette` / `test_palette_catalogue` under QT_QPA_PLATFORM=offscreen
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop application + Qt-free core library
**Performance Goals**: ranking stays O(n log n) over a few hundred entries; no measurable change at palette open
**Constraints**: mg_core never links Qt; offline (nothing sent); stored only on a run; MG-598 ordering unchanged with an empty history
**Scale/Scope**: about 300 palette entries; history at most 10 recent ids and at most 200 counted ids

## Constitution Check

- I Native toolchains: CMake + MSVC only; no new tools. PASS
- II Local-first, Qt-free core: history types and ranking in mg_core with no Qt and no network. PASS
- III Modular: GUI wiring stays in src/gui; route seams of MG-598 unchanged. PASS
- V Proportionate, honest verification: one planted fault (history ignored) armed by backlog.r8_516.ac01; AC-3 proven by
  real existing tests, not re-implemented. PASS
- VII Privacy: the history holds command ids only, no song content; kept in the local settings file. PASS
- Studio 2.0 human control: opening a panel never changes the song (FR-007, test). PASS

Post-design re-check: PASS (no new dialog, action or schema literal; no interface index change).

## Project Structure

### Documentation (this feature)

```text
specs/2789-mg-2789-extends-mg-598-command-palette/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/palette-history-contract.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/shell/palette.h   # PaletteHistory, record/encode/decode, searchPalette(entries, query, history)
src/shell/palette.cpp                 # implementation
src/gui/command_palette.{h,cpp}       # load at open, rank with history, record+store on run, focus opened panel
src/gui/palette_routes.{h,cpp}        # panelWidget(w, item): the widget an opened panel shows
tests/core_standalone/shell_palette_history_check.cpp   # Qt-free (backlog.r8_516.ac01_core)
tests/gui/test_command_palette.cpp    # history persists across windows; panel focus + song intact
tests/gui/test_palette_catalogue.cpp  # every available panel entry opens a visible panel, both shells
tests/shell.cmake, tests/qt/CMakeLists.txt   # registrations backlog.r8_516.ac01..ac05
```

**Structure Decision**: extend the existing MG-401/MG-598 files; one new Qt-free check program.

## Complexity Tracking

None.
