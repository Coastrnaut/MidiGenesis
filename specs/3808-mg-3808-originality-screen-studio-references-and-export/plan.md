# Implementation Plan: Originality screen in the studio (MG-3808)

**Branch**: `feat/g-originality-2` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A new widget `OriginalityPanel` becomes a tab of the Evaluation panel. It reads reference files with the reader that the
command uses, moved into the workspace library, and shows the report of `originalityScreenJson`. The window's bundle
export passes the chosen references to the bundle writer.

## Technical Context

**Language**: C++20, Qt Widgets in the studio only. **Dependencies**: none new.
**New files**: `include/midigenesis/workspace/screen_reference.h`, `src/workspace/screen_reference.cpp`,
`src/gui/originality_panel.h`, `src/gui/originality_panel.cpp`, `tests/gui/test_originality_panel.cpp`.
**Changed**: `src/gui/evaluation.h` and `.cpp` (one tab), `src/gui/mainwindow.cpp` (one line in `exportBundleTo`),
`src/cli/studio/studio_screen.cpp` (uses the moved reader; same messages).
**Tests**: two Qt tests in the real window, offscreen.
**Performance**: the screen runs on a worker thread; the window keeps painting.

## Constitution Check

- **I. Native toolchains**: the same Qt code on every platform. PASS.
- **II. Local-first, offline, deterministic core**: Qt stays in `src/gui`; no connection. PASS.
- **III. Modular engines**: the page only collects and shows; the report comes from mg_core. PASS.
- **IV. Verified MIDI correctness**: the song is read only. PASS.
- **V. Proportionate, honest verification**: the tests use the real window and compare files byte for byte. PASS.
- **VI. Honest quality, no unsupported claims**: the page shows the basis of the rates and the statement of the
  screen. PASS.
- **VII. Provenance, privacy and licence**: an approver is required; no path is stored. PASS.

Checked again after the design: no change.

## Project Structure

```text
src/gui/originality_panel.{h,cpp}
include/midigenesis/workspace/screen_reference.h, src/workspace/screen_reference.cpp
tests/gui/test_originality_panel.cpp
```
