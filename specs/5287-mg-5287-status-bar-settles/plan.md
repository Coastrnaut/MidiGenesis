# Implementation Plan: The status bar settles when it is narrow

**Branch**: `feat/mg-5287-status-bar-settles` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5287-mg-5287-status-bar-settles/spec.md`

## Summary

The status bar's fit (MG-536 follow-up, `src/gui/status_bar_fit.cpp`) runs again on every layout request of the bar, and
on a narrow bar each run changes the controls' texts twice (all full, then the lowest ranks short), which asks for the next
layout. The repair keeps a key of everything the fit's result depends on, taken when a fit ends; a fit whose key is the
same as at the end of the last fit returns at once and changes nothing. The rule that chooses the texts is untouched, so
the bar shows the texts of today. A test first: a new offscreen Qt test counts the bar's layout requests in one second at
several widths, after a text change, with longer texts and after a resize back to wide, after each trigger that must still refit (FR-003), and in a real studio window at
420 px; it also checks every control's text, tooltip, accessible description and accessible name against the rule.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang on the development platforms)

**Primary Dependencies**: Qt 6 Widgets (the GUI library only; `mg_core` is untouched)

**Storage**: N/A (nothing is stored)

**Testing**: Qt Test, offscreen (`QT_QPA_PLATFORM=offscreen`), through CTest; the new program is collected by the existing
`tests/gui/test_*.cpp` glob in `tests/qt/CMakeLists.txt` into `mg_studio_tests`

**Target Platform**: the studio on Windows x64, Linux x64 and macOS arm64

**Project Type**: desktop application (Qt Widgets)

**Performance Goals**: a bar left alone is laid out at most 5 times in one second (today: thousands at 420 px)

**Constraints**: the texts shown stay as today at every width (FR-002); no new words; offline; no provider

**Scale/Scope**: one source file changed (`src/gui/status_bar_fit.cpp`), one test file added, one ledger test name added

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| I. Native toolchains | C++ and CMake only; no new tool or language | Pass |
| II. Local-first, offline, Qt-free core | GUI only; `mg_core` untouched; no network | Pass |
| III. Modular engines, safe integrations | no provider, no integration touched | Pass |
| IV. Verified MIDI correctness | no MIDI path touched | Pass (N/A) |
| V. Proportionate, honest verification | a test that fails on today's code and passes after the repair; texts checked against the rule; real studio window at 420 px | Pass |
| VI. Honest, measurable quality | the bound (5 layouts in one second) is measured by the test, not claimed | Pass |
| VII. Provenance, privacy, licence | no data, no new words, MIT kept | Pass |
| Studio 2.0 rules | no workspace, provider or song change | Pass (N/A) |

Post-design re-check (after Phase 1): unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/5287-mg-5287-status-bar-settles/
├── spec.md
├── plan.md              # this file
├── research.md          # Phase 0
├── data-model.md        # Phase 1: the fit's key
├── quickstart.md        # Phase 1: how to see it red and green
├── contracts/
│   └── status-bar-fit.md  # the texts rule (unchanged) and the settle rule (new)
├── checklists/
│   └── requirements.md
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
src/gui/status_bar_fit.cpp        # the repair: the key, and the early return
tests/gui/test_status_bar_settles.cpp   # new offscreen test (collected by the tests/gui glob)
tests/qt/CMakeLists.txt           # one ledger name backlog.mg_5287.settles for the new program, RESOURCE_LOCK qt-offscreen
```

**Structure Decision**: the repair stays inside the existing fit object; the public functions in `status_bar_fit.h` keep
their signatures, so no caller changes.

## Same pattern elsewhere in src/gui (FR-005: listed, not changed)

Read at 4aab945a0d. "Repeats by itself" means the handler's own change can lead to the same handler again with nothing
else changing.

| File and place | Trigger | What it changes | Repeats by itself? |
|---|---|---|---|
| `src/gui/studio_shell.cpp:266-290` `EditTabs` (`event` on `LayoutRequest`, `resizeEvent`, `showEvent` → `fitCorner`) | layout request, resize, show of the edit tabs | the tab bar's least height (`CornerFitTabBar::setAtLeast`, `updateGeometry`) and the corner widget's position | No: `setAtLeast` only grows (returns when the height isn't larger), so the next layout finds nothing missing; the corner moves only when it is above 0. Bounded by the corner's height. |
| `src/gui/studio_shell.cpp:2952-2954` `StudioShell::eventFilter` (window `Resize`/`Show` → `fitTimer_` → `fitToWindow`) | window resize or show | folds panel areas, shows a status message | No: folding changes the docks, not the window's size; the timer is a single shot per resize. A message on the status bar can cause the bar's layout, which no longer loops after this feature. |
| `src/gui/panel_help.cpp:232-241` `PanelScrollArea` (`resizeEvent`, header `LayoutRequest`/`Show`/`Hide` → `layoutHeader`) | resize of the area, layout request of its header | the header's geometry and the viewport margins | Not seen to: `setGeometry` of the header to the size it already has sends no event; a changed width can change the header's height once (height for width). Worth a count if a panel is ever seen busy. |
| `src/gui/focus_ring.cpp:64-69` `FocusRing::eventFilter` (target `Resize`/`ChildAdded`) | the focused widget's resize | the ring's geometry, raise | No: the ring is a sibling overlay; its own geometry doesn't resize the target. |
| `src/gui/key_audition.cpp:155-161` `KeyAuditionStrip::eventFilter` (parent `Resize`) | the parent's resize | shows or hides the strip at 160 px | Possible flip only if showing the strip changed the parent's width across 160 px; it is guarded by `room == isHidden()` and the strip sits beside the roll inside the parent, so not seen. |
| `src/gui/pianoroll_raster.cpp:2055-2063` `LayeredRollWidget::resizeEvent` | resize of the roll | the GL surface and the findings/reasons overlays' geometry, the viewport, accessibility items | No: children placed inside the roll do not resize the roll. |
| `src/gui/timeline_view.cpp:204-215` `ArrangementTimelineView::resizeEvent` | resize of the timeline | the scroll bar's geometry, the viewport fit | No: the scroll bar is a child placed inside. |
| `src/gui/network_mode_link.cpp:44` | a click on the link | flushes posted layout requests once | No: not a handler; called once per click. |
| `src/gui/fit_label.cpp:28-38` `FitLabel::paintEvent` | paint | sets the tooltip when the text is cut | No: a tooltip change asks for no layout or paint. |

Only the status bar's fit both runs on its own layout request and changes texts there each time; it is the place repaired.

## Complexity Tracking

No constitution violation; nothing to justify.
