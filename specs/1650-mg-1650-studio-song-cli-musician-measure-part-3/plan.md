# Implementation Plan: Command palette music-term synonyms and an exact selection target

**Branch**: `feat/w1-g023-studio-song-cli` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Add the clarified synonyms to the Qt-free alias table (`paletteAliases`), add a Qt-free `paletteTargetText(entry)` that
writes the one-line description of an entry and what Enter does, and make the Qt palette put that line in its status
label whenever the selected row changes (and after each filter). Tests: the core palette check gains the new synonyms in
its music-term query table and a target-text case; a new offscreen Qt slot types each synonym in both shells, checks the
keys in the row and walks the selection with the keyboard, comparing the status line with the target text.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI only)
**Primary Dependencies**: mg_core shell palette (Qt-free); `src/gui/command_palette.cpp`
**Storage**: none
**Testing**: `core.shell_palette` (Qt-free); `backlog.cap_0234.ac03_palette_music_term_synonyms` =
`mg_studio_tests test_command_palette musicSynonymsListKeysAndTarget` (QT_QPA_PLATFORM=offscreen, timeout)
**Target Platform**: Windows x64 (Linux, macOS development builds)
**Constraints**: alias keys must be known command ids; mg_core stays Qt-free.

## Constitution Check

- Qt-free core: alias table and target text in src/shell (mg_core). Pass.
- Accessibility: the status label is already a spoken field; the new line is plain text. Pass.
- Offline: no change. Pass.

## Project Structure

```text
include/midigenesis/shell/palette.h          # paletteTargetText declaration
src/shell/palette.cpp                        # aliases + paletteTargetText
src/gui/command_palette.cpp                  # status line on selection change
tests/core_standalone/shell_palette_check.cpp
tests/gui/test_command_palette.cpp
tests/qt/CMakeLists.txt                      # registers the acceptance test
```

## Complexity Tracking

None.
