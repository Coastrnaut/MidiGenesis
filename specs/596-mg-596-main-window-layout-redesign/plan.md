# Implementation Plan: Main window layout redesign (MG-596)

**Branch**: `596-mg-596-main-window-layout-redesign` | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)

## Summary

Turn the five MG-393 workspaces of the Studio 2.0 shell into four task pages (Create, Edit, Arrange, Review) without
changing the persisted workspace model: pages are views (Review = Analyze overview or History section). Place the
catalogue's contextual panels on the pages (page table in the Qt-free core), host the four built panels that were
unreachable, put the AI song flow first on Create, retire the duplicate Return to start, keep View > Panels as a mirror,
embed the IA catalogue in mg_core and expose a page API for MG-598..MG-602.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets
**Primary Dependencies**: Qt 6 Widgets (GUI layer only); mg_core JSON parser (MG-013) for the embedded catalogue
**Storage**: per-user QSettings view preferences only (shell/workspace, shell/layout/<ws>/<level>); nothing in the song
**Testing**: Qt Test GUI suites (offscreen), Qt-free core checks (core-only preset), Python governance checkers
**Target Platform**: Windows x64
**Project Type**: desktop application (Qt Widgets) over a Qt-free core
**Performance Goals**: page switch is a view change (no measurement claimed; no timing benchmark in this feature)
**Constraints**: mg_core never links Qt/network; classic shell unchanged; stable object names; offline default
**Scale/Scope**: 4 pages, 26 managed docks, 215+ catalogue items

## Constitution Check

- I Native toolchain: MSVC/CMake/Qt 6 only. PASS.
- II Offline, deterministic core: page model and catalogue parse are Qt-free and network-free; nothing contacts a
  provider by being shown. PASS.
- III Modular: pages are a view layer over the one StudioDocument/workspace; no competing score. PASS.
- V Test-first: red logs of the new core check and GUI layout test recorded before implementation. PASS (planned).
- VI Honest: no usability claims; step counts are design targets checked by script. PASS.
- Studio 2.0 rules: one durable song workspace; switching never changes music; professional workspace modes kept. PASS.

## Design

### Qt-free core (mg_core, `midigenesis/shell`)

- `pages.h` / `src/shell/pages.cpp`: `StudioPage`, ids/labels/digits, `pageForWorkspace`, `workspaceForPage`,
  `reviewSectionForWorkspace`, `workspaceForReviewSection`, `TopTab` (MG-597), `panelRefForItem`, `builtPanelDocks`
  (RegionLockPanel->dockRegionLocks/Edit, ArrangementTemplatePanel->dockArrangementTemplates/Arrange,
  TimelineComparisonPanel->dockTimelineCompare/Review, AgentOverlayPanel->dockAgentOverlay/Arrange),
  `panelsTabOnlyDock` (dockMgl, dockGenerators, dockRoles, dockProviders), `stepsToPanel`.
- `ia_catalogue.h` / `src/shell/ia_catalogue.cpp`: embedded docs/round4/ux/ia-catalogue.json (configure-time bytes as the
  MG-410 tokens) parsed with `mg::Json`; `parseIaCatalogue` refuses missing sections, duplicate ids, unknown groups.
- `layout.cpp`: panel catalog +4 docks (26); page table rewritten from the catalogue homes (see data-model.md);
  `kLayoutVersion` 399 -> 596.

### GUI (mg_gui)

- `StudioShell`: page tab bar `workspaceTabs` now has 4 tabs (Create, Edit, Arrange, Review), data = page id; Review page
  `reviewPage` holds `reviewSections` (QTabWidget) with the old `analyzePage` and `historyPage` widgets as sections.
  `onViewState` maps workspace -> page and section. `page(Workspace)` returns the page widget (Review for Analyze and
  History). Create page `createPage`: AI card (`createAiCard`, button `createComposeWithAi` -> `composeWithAi()`,
  connection words from the online-offer policy) beside `composePage` (offline). Duplicate `actionTransportToStart`
  command removed from the Transport menu (dispatcher id kept for scripts). View > Workspaces menu texts: Create,
  Edit, Arrange, Review, Review > History.
- `StudioPages` (`studio_pages.h/.cpp`): seam (addToPage, review sections, pageChanged/reviewSectionChanged).
- Built panel docks created with `shellDock` (literal names, inventory scan).
- `applyLayout` merges core table + `StudioPages::addedPanels`.

### Data migration

- Saved `shell/workspace` values unchanged (same ids). Saved dock states with version 399 are ignored once (596).
- Catalogue: `current` and `reachable_today` of moved items updated; ai_song tab and Start screen action catalogued.

## Test plan (oracle = catalogue + page table)

- Core: `core.shell_pages` (pages, mapping, refs, built docks, steps, catalogue parse incl. negative inputs, every
  catalogue panel resolves to a dock); `core.shell_layout` updated (26 docks, page table, every dock on a page or in the
  Panels tab).
- GUI: `test_studio_pages` (layout per page x level, Create AI-first, Ctrl+1..5, Review sections, primary items without
  View menu, switching invariants while playing, addToPage seam, classic has no pages); updated
  `test_workspace_switcher`, `test_professional_mode`, `test_simple_mode`, `test_shell_parity` (documented differences),
  keyboard journey/action map, accessibility gate.
- Governance: `governance.ia_catalogue` (reachable count), ux.* inventory/capability checks, docs.

## Project Structure

### Documentation (this feature)

```text
specs/596-mg-596-main-window-layout-redesign/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/studio-pages-api.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/shell/{pages.h, ia_catalogue.h}   src/shell/{pages.cpp, ia_catalogue.cpp, layout.cpp}
src/gui/{studio_shell.*, studio_pages.*}               tests/core_standalone/shell_pages_check.cpp
tests/gui/test_studio_pages.cpp                        tests/round4_workspace.cmake
```

## Complexity Tracking

None: the five-workspace model is kept to avoid a migration; pages are a mapping.
