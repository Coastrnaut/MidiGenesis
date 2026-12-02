# Implementation Plan: MG-600 Review hub

**Branch**: `600-mg-600-review-hub` (agent worktree branch) | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/600-mg-600-review-hub/spec.md`

## Summary

A Qt-free table (`mg::shell` review hub model) names the seven Review sections, their views and actions with keys and
the catalogue items they serve; a Qt widget `ReviewHub` renders it (section list, action bar, view tabs) and hosts the
existing review widgets by moving them in. `ReviewHubWiring::populate` finds those widgets in a Studio 2.0 window
(AI composer tabs `approvals`, `workbench`, `proposal`, `variants`; the Compare dock; Variations, Quality and Evaluation
docks; the Roles host; the Analyze and History pages; a new single Timeline comparison panel) and binds actions to the
window's existing menu commands by object name. A Qt test reads the MG-584 catalogue and walks all 46 Review items by
keyboard, counting steps. The Review page container is MG-596's; the hub joins it via `StudioPages::addToPage` when
that lands, otherwise the seam is reported.

## Technical Context

**Language/Version**: C++20, MSVC (VS 2022 for CI, newer locally), /W4 /WX

**Primary Dependencies**: Qt 6 Widgets (gui layer only); mg_core (`mg::shell`) for the table; `mg::Json` in core check

**Storage**: per-user QSettings key `ui/review/section` (view preference only)

**Testing**: core standalone check `core.shell_review_hub` (every preset); QtTest `test_review_hub` (offscreen, real
studio window, catalogue read with QJsonDocument)

**Target Platform**: Windows x64 desktop

**Project Type**: desktop application (Studio 2.0 shell)

**Performance Goals**: none new (no benchmark; switching a section is a stacked-widget page change)

**Constraints**: core stays Qt/network-free; no provider contact; no song writes; files disjoint from MG-596..599

**Scale/Scope**: 7 sections, 15 views, about 40 actions, 46 catalogue items

## Constitution Check

- I Native toolchain: MSVC + CMake presets + Qt 6 Widgets only. PASS
- II Offline, Qt-free core: the table lives in mg_core without Qt; the hub opens no network object. PASS
- III Modular: the hub hosts existing panels and calls existing commands; no duplicate logic. PASS
- IV MIDI correctness: untouched (no song change). PASS
- V Test-first: red logs for both tests before implementation. PASS (planned)
- VI Honest claims: step counts are measured by the automated test; no usability claim. PASS
- VII Provenance/privacy: no data leaves; no new research source needed (design follows MG-584/MG-583). PASS
- Studio 2.0 durable composition: decisions remain the inbox's durable person decisions; versions via existing
  commands; no competing score. PASS

## Project Structure

### Documentation (this feature)

```text
specs/600-mg-600-review-hub/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/review-hub.md
└── tasks.md (speckit-tasks)
```

### Source Code

```text
include/midigenesis/shell/review_hub.h      # Qt-free sections/views/actions table + queries
src/shell/review_hub.cpp
src/gui/review_hub.h / .cpp                  # ReviewHub widget
src/gui/review_hub_wiring.h / .cpp           # populate(hub, MainWindow) seam
tests/core_standalone/shell_review_hub_check.cpp
tests/gui/test_review_hub.cpp
tests/round4_workspace.cmake                 # registration (new file, included once from tests/CMakeLists.txt)
```

**Structure Decision**: new files only, plus one-line additions to `src/gui/CMakeLists.txt`, `src/CMakeLists.txt`
(core source list, if not globbed) and `tests/CMakeLists.txt` (include). `studio_shell.*` is not edited (MG-596/597).

## Complexity Tracking

None.
