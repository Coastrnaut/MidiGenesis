# Implementation Plan: Reopening a song shows its plan; per-field plan choices reach adoption as the CLI's do

**Branch**: `feat/g-studio-window-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

- Qt-free (mg_core): `composer::planSectionStates(plan draft, session view or null, plan approved)` in
  `include/midigenesis/composer/ai_song_flow.h` / `src/composer/ai_song_flow.cpp` returns one row per plan section
  (label, bars from `orch::previewPlan`, state from the closed list of the spec's clarifications), using the section
  tasks whose bar range overlaps the section.
- GUI (additive blocks): `AiSongFlow` reads the adopted plan (`orch::PlanEditor::load` of the attempt's adopted plan),
  its guided session (`orch::SessionService::load`, `orch::GuidedMode::status`) and computes the rows in
  `refreshAdoptedPlan()`, called from `begin()`, after a successful `approvePlan()` and from `composerUpdated()`; it
  emits `planSectionsChanged()` and, on reaching generate or approve, `adoptedPlanReady(mgl, source)` with the
  generation MGL of the adopted plan (`composer::generationPlanText`). `AiSongFlowPanel` gets a read-only list
  `aiSongPlanSections` ("Plan sections") shown only when rows exist. `StudioShell` connects `adoptedPlanReady` to the
  plan card's new `showApprovedPlan` (source Accepted: the card says the plan is stored in the song) in a new block.
- AC-4 is already met by MG-1280 (checkboxes, `adoptAndStart` with the accept list); a new parity test approves in the
  window with each of the four lists and compares the adoption record's decisions and the adopted tempo and metre with
  `orch::planValueDecisions` + `orch::applyPlanValueDecisions` for the same list, the two calls `studio song` makes.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the GUI and tests
**Primary Dependencies**: `src/gui/ai_song_flow.*`, `src/gui/studio_shell.cpp`, `src/composer/ai_song_flow.cpp`,
`midigenesis/orchestration/{plan_editing,session_service,guided_mode,llm_song_plan}.h`
**Storage**: read only (no new records)
**Testing**: new `tests/gui/test_plan_reopen_parity.cpp` (tests/gui glob into mg_studio_tests), registered in
`tests/qt/CMakeLists.txt` as `gui.ai_song_flow.reopen_shows_plan` (slot `reopenShowsPlan`) and
`gui.ai_song_flow.accept_plan_value_parity` (slot `acceptPlanValueParity`), offscreen, RESOURCE_LOCK qt-offscreen,
timeout 300. Qt-only tests: no row in the gate's core dropped list. Capability-map rows and the UX inventory for the new
list control.
**Constraints**: no provider contact on reopen (the scripted mock's call count is checked); mg_core stays Qt-free;
mainwindow and studio_shell edits additive in separate blocks.

## Constitution Check

- Studio 2.0 durable composition: reads the durable records only; no new state. Pass.
- Offline default / no silent resend: reopening sends nothing (checked). Pass.
- Qt-free core: the state rule is in mg_core without Qt. Pass.
- Honest verification: parity is checked against the CLI's own decision functions on four lists. Pass.

## Project Structure

```text
include/midigenesis/composer/ai_song_flow.h   # PlanSectionState, planSectionStates
src/composer/ai_song_flow.cpp
src/gui/ai_song_flow.h/.cpp                    # refreshAdoptedPlan, planSections, signals, panel list
src/gui/studio_shell.cpp                       # adoptedPlanReady -> plan card
tests/gui/test_plan_reopen_parity.cpp
tests/qt/CMakeLists.txt
tools/repo_check/data/ux/capability-map.md, tools/repo_check/data/ux/inventory.json
```

## Complexity Tracking

None. Post-design re-check: unchanged, all pass.
