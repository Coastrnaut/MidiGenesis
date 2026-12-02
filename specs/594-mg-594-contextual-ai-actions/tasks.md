# Tasks: MG-594 Contextual AI actions

**Input**: spec.md, plan.md, data-model.md, contracts/contextual-actions.md, research.md, quickstart.md
**Tests**: required (constitution V, test-first with a red-phase log).

## Phase 1: Setup

- [X] T001 Register the Qt-free check `core.contextual_actions` in tests/round4_ai_flow.cmake and include it from tests/CMakeLists.txt
- [X] T002 [P] Declare the public interface (enums, EditorContext, ContextTarget, ContextActionRequest, ContextActionPreview, ContextActionView, ContextProviderSeam, ContextActionService) in include/midigenesis/orchestration/contextual_actions.h with stub definitions in src/orchestration/contextual_actions.cpp returning `ctx.unimplemented`

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/contextual_actions_check.cpp covering FR-001..FR-016 (targets table; preview writes nothing; regenerate/vary/revise offline create candidates waiting in the inbox with the branch head unchanged; approving equals the preview; `ctx.stale`, `ctx.not_permitted`, `ws.service.read_only`, `ctx.no_change`, `ctx.provider_unavailable`; mock seam dispatch-before-call, accepted, out-of-region refused, failed; interrupted/uncertain listing; locked notes unchanged)
- [X] T004 Build and run the check against the stubs; save the failing output to .autonomy/evidence/MG-594/red-phase.log

## Phase 3: User Story 1 - Regenerate a selection offline (P1)

**Independent test**: selection -> preview counts -> create -> one inbox item, main unchanged, approve equals preview.

- [X] T005 [US1] Implement `contextTargets` / `resolveContextTarget` (selection bars from note onsets; section bars "1-based inclusive"; track = whole song; locked tracks excluded; errors `ctx.empty`, `ctx.locked`, `ctx.bars`) in src/orchestration/contextual_actions.cpp
- [X] T006 [US1] Implement `validateContextRequest` (count "vary 1..8; regenerate and revise 1", seed "0..2^53-1", text "0..2000 bytes; required for the provider route", profile rules, edit rules) and canonical `contextRequestToJson`
- [X] T007 [US1] Implement `preview` for regenerate (nativeVariantGenerator over a VariantWork built from the branch head; MG-362 check; digest = SHA-256(base revision + request JSON))
- [X] T008 [US1] Implement `create` for the offline regenerate path: refusals before writes, saveRegionInstruction, one-task guided session, `context.action`, system moves to running, MG-457 job (count 1) + run, staging of the first stored candidate, `context.result`

## Phase 4: User Story 2 - Vary a section or a track (P1)

- [X] T009 [US2] Extend preview and create to vary (count 1..8, seeds base + index, duplicates and no-change alternatives reported) in src/orchestration/contextual_actions.cpp

## Phase 5: User Story 3 - Revise with a typed edit (P2)

- [X] T010 [US3] Implement revise offline: MG-456 nativeCorrectionPatch on the target with chosen notes, checkInstructionPatch, storeIngestedCandidate with the task row, skipped locked notes in the preview

## Phase 6: User Story 4 - Ask a connected model (P2)

- [X] T011 [US4] Implement the provider route: MG-453 payload in the preview, `ctx.provider_unavailable` without a seam, `context.dispatch` + markDispatchIntent before calling the seam, ingestion of each role result, refused/failed outcomes, task failed when nothing stored
- [X] T012 [US4] Implement `list` / `load` replay (interrupted, uncertain, stored, refused, failed)

## Phase 7: User Story 5 - Same actions everywhere (P3)

- [X] T013 [P] [US5] Write tests/gui/test_context_ai_actions.cpp (offscreen): ContextMenu events with keyboard reason on a LayeredRollWidget, a PianoRollWidget and an ArrangementTimelineView list the actions with reasons; toolbar actions have shortcuts and accessible names; dialog preview then create produces one inbox item and leaves main unchanged
- [X] T014 [US5] Implement src/gui/context_ai_actions.{h,cpp} (event-filter hooks, menu builder, toolbar `toolbarAiActions`, provider seam setter, context readers for the shared selection, classic roll and timeline)
- [X] T015 [US5] Implement src/gui/context_action_dialog.{h,cpp} (preview text, count, edit kind and amount, words, route, Refresh, Create candidate enabled only for a current valid preview, status, accessible names)
- [X] T016 [US5] Install from src/gui/mainwindow.cpp with one call after the shell is built (no header change)

## Phase 8: Polish

- [X] T017 [P] Research note docs/round4/research/contextual-ai-actions.md and sources S1060-S1062 in docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`
- [X] T018 Build Release and core Release (-j 6); run targeted tests, the reused engine checks (core.variant_jobs, core.region_instructions, core.approval_inbox, core.revision_request) and save logs under .autonomy/evidence/MG-594/
- [X] T019 Evidence README .autonomy/evidence/MG-594/README.md (commands, results, limitations: mock seam only, no real provider, one session per action)

## Optional real validation (not part of this gate)

- Owner walkthrough in the native studio with a real provider after MG-590 lands (MG-607).

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T008) -> US2, US3, US4 (independent of each other) -> US5 -> Polish.
Parallel: T013 with T009-T012; T017 any time.

## Implementation strategy

MVP = US1 (offline regenerate). Then vary, revise, provider route, then the editor hooks.
