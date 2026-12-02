# Implementation Plan: MG-592 AI song creation flow

**Branch**: `592-mg-592-ai-song-creation-flow` (worktree branch) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Sequencing divergence**: built after MG-593 (the planner it uses), which the plan orders after it; MG-585..MG-591 parallel (seams).

## Summary

1. **Core** (`include/midigenesis/composer/ai_song_flow.h`, `src/composer/ai_song_flow.cpp`, Qt-free):
   `AiFlowStep` (brief, plan, review, generate, approve) with labels; `flowSnapshot(song, branch)` derives the step from the MG-447 brief draft and the MG-593 plan history (single authority, read-only); `generationPlanText(proposedMgl, reviewed)` writes the reviewed plan back into the proposed MGL (title, key, tempo, metre, sections with their type/energy/harmony kept by name) and requires `mgl::checkPlan` to pass.
2. **GUI controller** (`src/gui/ai_song_flow.{h,cpp}`): `AiSongFlow` (QObject) with seams `ProviderSource` (default: the composer session's consent-gated provider, `ComposerSessionService::grantProvider()`), `BriefSource` (Brief tab), `SessionsSource` (composer services), `DraftSource` (plan editor form). `askForPlan()` saves the brief (`saveForDispatch`), then `SongSessionPlanner::begin` (GUI thread, write-ahead), the send on a `QtConcurrent` worker, `receive` on the GUI thread (repair once), and emits `planReady` only after the result is stored. Fallback: announced in the step tab and to the MG-537 alert center; `continueOffline()` requires the announcement to have been shown. `approvePlan()` checks the generation MGL first, then `adoptAndStart` (saved plan, session, guided approval, ready tasks), then `ComposerSessionService::startFromPlanText` (roles off-thread; staged proposals persisted before `updated`, MG-330). Step Approve after generation.
3. **Step tab** `AiSongFlowPanel`: steps as text (done / current step / to do), status line (selectable, named), primary action per step, Continue offline (only when announced), Cancel step.
4. **Integration** (`src/gui/studio_shell.cpp`): the step tab is the first AI composer tab `ai_song` ("Compose with AI"; catalogued in `src/shell/composer_access.cpp` with `aiSongPrimary`, `aiSongStatus`); `planReady` -> plan card `showProposedPlan` (new small method reusing the card) and plan editor `openDraft`; step changes select the matching existing tab (Brief, Plan card, Session). Entry point `StudioShell::composeWithAi()` (show dock, step tab, `begin()`), exposed as `MainWindow::composeWithAi()` for MG-586.
5. **Composer session** (`src/gui/composer_session.{h,cpp}`): `startFromPlanText(text, params)` (startFromPlan uses it with the MGL panel text) and `grantProvider()` (the consent part of chooseProvider extracted unchanged).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets, QtConcurrent
**Primary Dependencies**: MG-593 planner, MG-447 brief, MG-451 plan card, MG-452 plan editor, MG-221/MG-330 composer session, MG-465 composer tabs, MG-537 alerts
**Storage**: existing workspace records only (no migration, no flow-state table)
**Testing**: `core.ai_song_flow` (Qt-free: step derivation over a memory store for each stage; generation plan text: unchanged, edited bars, renamed/added section, invalid edit refused); `test_ai_song_flow` (offscreen MainWindow over a real song workspace with a scripted mock provider injected at the seam: entry point, brief saved before the request, request recorded before the send, proposal stored before planReady, plan card and editor show it, approval starts session and generation, proposals persisted before listed, approve one change -> main gets one version; no-provider fallback announced, offline plan only after Continue offline; reopen derives Review/Approve with zero provider calls); updated `test_composer_accessibility` / `composer_access_check` via the catalogue
**Constraints**: no new dock; GUI thread owns stores; sends off-thread; zero network in tests
**Scale/Scope**: one flow per window

## Constitution Check

I native toolchain PASS; II offline default and announced fallback PASS; III provider via factory seam PASS; V test-first (red logs) PASS planned; VI mocks labelled, real pending MG-606/607 PASS; VII no raw replies stored, minimized brief PASS; Studio 2.0 durability (save before display, person approves) PASS.

## Project Structure

```text
include/midigenesis/composer/ai_song_flow.h      (new)
src/composer/ai_song_flow.cpp                     (new, core)
src/gui/ai_song_flow.h, src/gui/ai_song_flow.cpp  (new)
src/gui/composer_session.h/.cpp                   (startFromPlanText, grantProvider)
src/gui/plan_card_panel.h/.cpp                    (showProposedPlan)
src/gui/studio_shell.h/.cpp, src/gui/mainwindow.h/.cpp (tab, wiring, composeWithAi)
src/shell/composer_access.cpp                     (catalogue row)
tests/core_standalone/ai_song_flow_check.cpp, tests/round4_ai_song.cmake
tests/gui/test_ai_song_flow.cpp                   (globbed; RUN_SERIAL)
```

## Complexity Tracking

None.
