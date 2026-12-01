# Implementation Plan: MG-515 Instrument browser

**Branch**: worktree branch (spec dir `515-mg-515-instrument-browser`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

- **Core** (mg_core): `include/midigenesis/export/instrument_browser.h` and `src/export/instrument_browser.cpp` provide `GmProgram`, `gmFamilyName`, `gmPrograms` (names from the existing `gmProgramName`), `searchGmPrograms` (case-insensitive, every word must match name or family; a 1–3 digit query matches the 1-based number; optional family filter), `makePitchPreview` (a one-note composition at 120 BPM with typed refusals), and `setTrackInstrument` (refuses missing, locked, percussion-channel and out-of-range).
- **GUI**: `src/gui/instrument_browser.{h,cpp}` adds `InstrumentBrowserPanel` (search, family, results list, pitch spin box with note name, Audition, Stop, track combo, "Set track instrument", status). It claims the shared transport as `InstrumentPreview` with the backend getter from the instrument preview panel (MG-514). The mutation goes through `StudioDocument::apply` (the MG-327 seam, commented in the code). MainWindow adds the dock `instrumentBrowserDock`, the View action `actionInstrumentBrowser` and `instrumentBrowser()`.
- The UX inventory is regenerated.

## Technical Context

**Language/Version**: C++20 /W4 /WX, Qt 6 Widgets
**Testing**:
- `tests/unit/test_instrument_browser.cpp`: catalogue, search, silent-tail renders, refusals and set rules
- `tests/core_standalone/instrument_browser_check.cpp` (`core.instrument_browser_standalone`)
- `tests/gui/test_instrument_browser.cpp`: dock and accessible names, audition no-stuck matrix, one undo step, locks and drums, song invalidated. It starts the studio, so it runs RUN_SERIAL.
**Constraints**: no score copy in the panel, the UI thread only, logical playback in tests.

## Constitution Check

- II: the core logic is Qt-free. Pass.
- V: test-first. Planned.
- Studio 2.0 human control: only an explicit button mutates the score, as one step, with locks respected. Pass.

## Project Structure

```text
include/midigenesis/export/instrument_browser.h, src/export/instrument_browser.cpp  (new)
src/gui/instrument_browser.{h,cpp} (new), src/gui/mainwindow.{h,cpp}                (dock, action)
tests/unit/test_instrument_browser.cpp, tests/core_standalone/instrument_browser_check.cpp, tests/gui/test_instrument_browser.cpp
docs/round3/ux/inventory.*                                                           (regenerated)
docs/round3/research/mg-515-instrument-browser.md                                   (S484, S151, S482)
```
