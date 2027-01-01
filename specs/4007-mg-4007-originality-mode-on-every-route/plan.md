# Implementation Plan: The originality check searches every voice on every route (MG-4007)

**Branch**: `feat/mg-5009-originality-nothing-compared` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The core already has the three modes. The assistant tool passes one on and, for the two modes that search inner voices, gives the core every note of
the reference. The bundle options get a mode, and the window fills it from the page at the moment of the export.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: none new; mg_core, mg_mcp and the studio window (Qt 6 Widgets)
**Storage**: none; `originality_screen.json` keeps its form
**Testing**: one check over the tool and the bundle, one slot of the offscreen window test
**Target Platform**: Windows x64 of record; Linux and macOS
**Constraints**: the tool count stays; without a mode no byte changes outside the window
**Scale/Scope**: five source files

## Constitution Check

- Qt stays out of the core: the mode is a core value, the window only hands it over. Pass.
- Honest measurement: every report names its mode, and the error numbers keep their note. Pass.
- Compatible interface: both fields are optional. Pass.
- V: every requirement has a planted fault. Pass.
- Wording read by an AI waits for the owner. Pass: the tool's sentence isn't changed.

## Project Structure

```text
src/mcp/tools/inspection_tools.cpp                  the field, the whole song of a reference, the result form
include/midigenesis/export/package.h                BundleOptions::screenMode, default Top
src/export/package.cpp                              passes it on beside tracks and features
src/gui/originality_panel.h, .cpp                   mode() for the export; the sentence about the file
src/gui/mainwindow.cpp                              sets the mode where it fills the references
tests/core_standalone/mg4007_screen_mode_check.cpp, tests/originality_screen.cmake
tests/gui/test_originality_panel.cpp, tests/qt/CMakeLists.txt
tests/fixtures/mcp/interop/tools.catalog.txt and the generated lists, renewed by their tools
docs/mcp/README.md                                  the row of `score.screen`
```

**Structure Decision**: no new layer. The choice travels in the options that both routes already have.

## Tests

| Test | Requirements |
|---|---|
| `mcp.screen_mode` | FR-001, FR-002, FR-005, FR-006, FR-007 |
| `export.bundle_screen_mode` | FR-003, FR-005 |
| `backlog.mg4007.window_export_mode` | FR-004, FR-008 |

## Other work in the same files

MG-5009 and MG-4009 are below this feature. MG-4008 (first choice of the page, names of the modes) comes after it.

## Complexity Tracking

None.
