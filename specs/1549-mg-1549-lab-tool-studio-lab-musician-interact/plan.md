# Implementation Plan: Generator preview audition and transition window (MG-1549)

**Branch**: `feat/g-audit-lab` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

GeneratorBrowserPanel (src/gui/generator_browser.{h,cpp}) gains an Audition button and `setTransport(TransportService*)`
(wired in mainwindow.cpp once both exist). Audition runs the MG-1544 asynchronous preview; when its result arrives the
preview's own composition (`gen::previewComposition`, a copy: the song is never touched) is loaded into the transport
as the instrument-preview owner and played, and the click-to-play time is kept (`lastAuditionMs()`). A repeat click on
Preview or Audition with an unchanged request cancels the running preparation; a changed request restarts (MG-1544).
The transition detectors (src/analysis/transition_detectors.cpp, Qt-free) take `TransitionOptions{windowBars = 1}`;
with N bars the window is the N bars before the boundary (cut at bar 1) and thinning compares it with the N bars before
it. Reports made with N != 1 carry `window_bars` per boundary; the default report is byte-identical.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (GUI only) · **Primary Dependencies**: none new
**Testing**: Qt Test (offscreen, timeout) in mg_qt_tests / tests/gui; mg_core_tests check for the detectors
**Target Platform**: Windows x64 of record; Linux, macOS dev · **Project Type**: desktop app + Qt-free core
**Performance Goals**: click-to-play <= 1 s; event-loop turnaround < 100 ms while preparing
**Constraints**: mg_core Qt-free; default detector output unchanged; offline (no device needed: logical playback)

## Constitution Check

I native C++ PASS · II deterministic core (detectors deterministic, option default unchanged) PASS · III offline, no
provider PASS · IV song unchanged by audition PASS · V tests with planted negatives PASS · VI no audibility claim (tests
check transport ownership and playing state, not speakers) PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/analysis/transition_detectors.h, src/analysis/transition_detectors.cpp   # TransitionOptions
tests/album/checks/transition_detectors_check.cpp      # unchanged default checks stay
tests/album/checks/mg1549_transition_window_check.cpp  # AC-3 (new, mg_core_tests)
src/gui/generator_browser.{h,cpp}                      # Audition, repeat-click cancel, setTransport
src/gui/mainwindow.cpp                                 # wire the transport into the panel
tests/gui/test_mg1549_preview_audition.cpp             # AC-1, AC-2 (new)
tools/repo_check/data/ux/inventory.*                   # regenerated for the new button
```

**Structure Decision**: existing modules. Off-limits slots untouched (no piano roll, MGL grammar, factory, export).

## Complexity Tracking

None.
