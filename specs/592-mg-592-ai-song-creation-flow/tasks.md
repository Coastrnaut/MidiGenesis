# Tasks: MG-592 AI song creation flow

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ai-song-flow.md, quickstart.md
**Tests**: required (test-first, red logs in .autonomy/evidence/MG-592/).

## Phase 1: Setup

- [X] T001 Register `ai_song_flow_check` (mg_core only, every preset) as `core.ai_song_flow` in tests/round4_ai_song.cmake; register `test_ai_song_flow` RUN_SERIAL in tests/round4_ai_song.cmake (inside the Qt block) or via the tests/gui glob
- [X] T002 Declare the core interface in include/midigenesis/composer/ai_song_flow.h with stubs in src/composer/ai_song_flow.cpp; declare `AiSongFlow`/`AiSongFlowPanel` in src/gui/ai_song_flow.h with stubs; add `startFromPlanText`, `grantProvider` to src/gui/composer_session.h, `showProposedPlan` to src/gui/plan_card_panel.h, `composeWithAi` to src/gui/studio_shell.h and src/gui/mainwindow.h

## Phase 2: Tests first

- [X] T003 Write tests/core_standalone/ai_song_flow_check.cpp: step derivation for no brief / brief / uncertain / refused / proposed / adopted; generationPlanText unchanged, edited bars, renamed section, invalid edit refused (`composer.flow.plan`), unloadable MGL (`composer.flow.mgl`)
- [X] T004 Write tests/gui/test_ai_song_flow.cpp (offscreen MainWindow, studio2 shell, real song workspace, scripted mock provider injected through `AiSongFlow::setProviderSource`): entry point; brief saved before request; request event before send; result stored before planReady; plan card and plan editor show the proposal; approval starts session (tasks ready) and composer generation; staged proposals stored before listed; approving one changes main by one version; fallback with no provider announced, Continue offline only then; reopen derives the step with zero provider calls; accessible names
- [X] T005 Build against the stubs and save failing runs to .autonomy/evidence/MG-592/red-phase.log

## Phase 3: User Story 1 (P1) end to end

- [X] T006 [US1] Implement src/composer/ai_song_flow.cpp (flowSnapshot, generationPlanText)
- [X] T007 [US1] Implement ComposerSessionService::grantProvider (extracted from chooseProvider, unchanged behaviour) and startFromPlanText in src/gui/composer_session.cpp
- [X] T008 [US1] Implement PlanCardPanel::showProposedPlan in src/gui/plan_card_panel.cpp
- [X] T009 [US1] Implement AiSongFlow and AiSongFlowPanel in src/gui/ai_song_flow.cpp
- [X] T010 [US1] Wire the `ai_song` tab, planReady -> plan card/editor, step -> tab selection, alerts, composeWithAi in src/gui/studio_shell.cpp and src/gui/mainwindow.cpp; catalogue row in src/shell/composer_access.cpp

## Phase 4: User Story 2 (P1) fallback

- [X] T011 [US2] Fallback announcement (status text, MG-537 alert, Continue offline visibility, shown marking) in src/gui/ai_song_flow.cpp and src/gui/studio_shell.cpp

## Phase 5: User Story 3 (P2) reopen

- [X] T012 [US3] begin() derives the step from durable records and re-shows a stored proposal without contacting a provider in src/gui/ai_song_flow.cpp

## Phase 6: Polish

- [X] T013 Release build; ctest of the feature tests plus composer accessibility, composer access, dock consolidation, composer journey, composer session, plan card, plan editor, brief, focus traversal, accessible naming; logs in .autonomy/evidence/MG-592/
- [X] T014 Core-only Release build and `core.ai_song_flow`; logs
- [X] T015 Evidence README (.autonomy/evidence/MG-592/README.md): divergence, mocks labelled, real run pending MG-606/MG-607, MG-466 divergence closure, seams for MG-586..MG-590
- [X] T016 `git merge main` (never reset) before finishing; rebuild and rerun the targeted tests (2026-12-02: main had no new commits since 968e8d2; nothing to merge)

## Optional real validation (not in this feature)

- MG-606/MG-607: the same flow with the owner's real Claude key and local Qwen within the owner spend cap.

## Dependencies

T001-T005 -> US1 -> US2 -> US3 -> Polish. Parallel: T006 (core) and T008 (plan card) touch disjoint files.

## Implementation strategy

MVP = US1 (end-to-end with a connected provider); then the announced fallback (US2) and reopen (US3).
Test map: FR-001/002/011 -> test_ai_song_flow + test_composer_accessibility; FR-003/004/005 -> test_ai_song_flow; FR-006/007 -> test_ai_song_flow (+ core.ai_song_flow generation text); FR-008 -> test_ai_song_flow fallback; FR-009 -> seam injection; FR-010 -> core.ai_song_flow + reopen; FR-012 -> regression selection.

## Phase 7: Convergence

- [X] T017 Record in .autonomy/evidence/MG-592/README.md that menu and command-palette bindings of composeWithAi are left to MG-586/MG-598 (catalogue owners) and that the Compose with AI tab is the reachable path until then, per FR-001 (partial)
