# Implementation Plan: MG-467 Role catalog view

**Branch**: `worktree-agent-a0a1c2bec0e2554d8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A read-only catalog of the 20 built-in role contracts with their real capabilities and, for a chosen stored session,
one honest status per role (available, assigned, skipped, completed, contract only, unknown). The status logic lives in
mg_core as a pure function over neutral inputs; adapters read the two real sources (MG-359 durable sessions, MG-330
composer session record). A Qt Widgets panel shows it with word + symbol + token colour.

Core (Qt-free, module `orchestration`, part of mg_core):
- `include/midigenesis/orchestration/agent_viz.h`, `src/orchestration/agent_viz.cpp` (shared by MG-467..471): status
  cue table (`VizCue {word, symbol, colorToken, icon}`), `vizStatusColor(theme, token)` reading the embedded MG-312
  design tokens (`roll::TrackPalette::embeddedTokens()`), `containsPercentOrEstimate(text)` helper used by tests.
- `include/midigenesis/orchestration/role_catalog_view.h`, `src/orchestration/role_catalog_view.cpp`:
  - `RoleCapability roleCapability(const RoleProfile&)`: proposesChanges, mayUseProvider, task kinds
    (`allTaskKinds()` with `roleForTaskKind`), coordinator stage (`coordinatorStage`), tool count
    (`roleToolNames`), `runnable = !taskKinds.empty() || coordinatorStage`.
  - `RoleWorkItem {role, state word, id}` neutral input; `roleWorkFromSession(const SessionView&)` (state =
    `taskStateName`, skipped when the record status is `skipped`), `roleWorkFromComposerSession(const ws::SessionRecord&)`.
  - `RoleCatalog buildRoleCatalog(const std::vector<RoleWorkItem>* work, RoleCatalogSource source)`; `work == nullptr`
    = no session (capabilities only). `RoleCatalog::failed(source, code, message)` = unknown statuses.
  - `std::vector<RoleCatalogSource> roleCatalogSources(ws::WorkspaceService&, std::string_view branch)` and
    `RoleCatalog roleCatalogFor(ws::WorkspaceService&, const RoleCatalogSource&)`: read-only (`store().read()`,
    `loadSessionFrom`, `ws::latestDrafts` + `parseSessionRecord`); errors become a failed catalog, never a guess.
  - `RoleCatalog::text()` plain listing (accessibility, tests).

Qt (mg_gui):
- `src/gui/role_catalog_panel.{h,cpp}`: `RoleCatalogPanel(StudioDocument*)`: source combo (sessions newest first,
  composer session, "No session"), role list (QListWidget, one item per role: symbol + title + status word, token
  colour from the panel palette's theme), detail text (contract + capabilities + counts), Refresh button, status line.
  Re-reads on open, source change, `StudioDocument::changed` and Refresh; no timer. Legacy mode: capabilities and a
  note that work is recorded only in a song workspace. Not docked (seam: shell integration owner), like MG-444.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets in the GUI only.
**Primary Dependencies**: existing role profiles (MG-218), task DAG (MG-358), coordinator (MG-212), role tools
(MG-361), session service (MG-359/360), composer session record (MG-330), design tokens (MG-312).
**Storage**: none new; read-only snapshot reads (`WorkspaceStore::read()`), no transaction.
**Testing**: `core.agentviz_role_catalog` (tests/core_standalone/agentviz_role_catalog_check.cpp, memory store);
`test_role_catalog_panel` (tests/gui, offscreen, on-disk SQLite workspace via StudioDocument::attachWorkspace).
**Target Platform**: Windows x64.
**Performance Goals**: catalog build < 10 ms for 512 tasks (bounded by kMaxPlannedTasks); UI thread read is one snapshot.
**Constraints**: zero writes, zero network; no percentages.
**Scale/Scope**: 20 roles; up to 512 tasks per session.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free core | Pass (model in mg_core `orchestration`; panel in mg_gui) |
| III Optional integrations | Pass (no provider, no network) |
| V Test-first | Pass (red logs before implementation) |
| VI Honest claims | Pass (stored states only; unknown shown as unknown; contract-only roles labelled) |
| VII Privacy | Pass (ids and contract text only) |
| Studio 2.0 durable workspace | Pass (read-only snapshots; no competing state) |

## Project Structure

### Documentation (this feature)

```text
specs/467-mg-467-role-catalog-view/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/role-catalog.md,
checklists/{requirements,role-catalog}.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/{agent_viz,role_catalog_view}.h, src/orchestration/{agent_viz,role_catalog_view}.cpp
src/gui/role_catalog_panel.{h,cpp}
tests/core_standalone/agentviz_role_catalog_check.cpp, tests/gui/test_role_catalog_panel.cpp
tests/agentviz.cmake (new; one include line in tests/CMakeLists.txt)
docs/round3/research/mg-467-role-catalog-view.md; sources S840, S841
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
