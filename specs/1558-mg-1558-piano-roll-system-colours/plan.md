# Implementation Plan: Piano roll in the system high-contrast colours

**Branch**: `feat/g-pianoroll` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function overlays the four system contrast colours (window, window text, highlight, highlighted text) on the
roll's render theme: canvas and row shade take the window colour; text, bar and beat lines the window-text colour; the
selection (selected-note outline, lasso, drag preview) and the play cursor the highlight colour. The studio window reads
the system pairs only while the system high-contrast flag is on and the studio follows the system theme or uses its own
high-contrast theme, and hands them to the shell, which applies them to the layered roll after the token theme. Off
that state nothing changes.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the window and the roll view

**Primary Dependencies**: none new (Windows `GetSysColor` for the real system colours, behind the existing `_WIN32`
system-theme read in the main window)

**Storage**: none; display state only, nothing saved

**Testing**: CTest `backlog.cap_0192.ac03_roll_uses_system_contrast_palette` (offscreen, simulated system theme and
pairs) and the Qt-free palette check `core.pianoroll_palette` (overlay function)

**Target Platform**: Windows x64 (record); Linux and macOS report no system pairs and keep today's behaviour

**Project Type**: desktop application

**Performance Goals**: no extra work per frame (the theme is computed once per theme change)

**Constraints**: byte-identical drawing when the system high-contrast theme is off; mg_core stays Qt-free

**Scale/Scope**: one function in the Qt-free piano roll palette, three small hooks in the window, shell and roll view

## Constitution Check

- I (native toolchains, Qt-free core): the overlay is Qt-free in mg_core; reading the system is in the Qt window. Pass.
- II (offline, deterministic): no network; same pairs give the same theme. Pass.
- III (modules, safe integrations): only the existing theme path changes. Pass.
- IV (MIDI correctness): no song data touched. Pass.
- V (proportionate verification): one acceptance test plus core checks with planted values. Pass.
- VI (honest claims): the test simulates the system; no claim about real system themes beyond the read. Pass.
- VII (privacy, provenance, licence): nothing stored or sent. Pass.

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/1558-mg-1558-piano-roll-system-colours/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/system-contrast.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/pianoroll/palette.h, src/pianoroll/palette.cpp   # SystemContrastPairs, withSystemContrast
src/gui/pianoroll_raster.h/.cpp                                       # roll keeps optional pairs, applies after tokens
src/gui/studio_shell.h/.cpp                                           # shell passes pairs to the layered roll
src/gui/mainwindow.h/.cpp                                             # reads the system pairs (probe for tests)
tests/core_standalone/pianoroll_palette_check.cpp                     # overlay function
tests/gui/test_theme_tokens.cpp, tests/qt/CMakeLists.txt              # acceptance test and its CTest name
```

**Structure Decision**: extend the existing MG-410 palette module and the MG-403 theme path; no new module.

## Complexity Tracking

None.
