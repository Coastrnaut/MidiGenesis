# Tasks: MG-593 LLM planning in song sessions

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/llm-song-plan.md, quickstart.md
**Tests**: required (constitution V, test-first; red log before implementation).

## Phase 1: Setup

- [X] T001 Register `llm_song_plan_check` (mg_core only, every preset) as CTest `core.llm_song_plan` in tests/round4_ai_song.cmake and include it from tests/CMakeLists.txt
- [X] T002 Declare the public interface (types, constants `kLlmPlanEventSchema = "mg.plan.llm/1"`, events `plan.llm.request|result|adopted`, `kMaxLlmPlanReplyBytes = 65536`, `kMaxLlmPlanReasons = 20`, `kMaxLlmPlanReasonBytes = 300`, `kMaxLlmPlanRepairTurns = 1`) in include/midigenesis/orchestration/llm_song_plan.h with stub definitions in src/orchestration/llm_song_plan.cpp so the check compiles

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/llm_song_plan_check.cpp covering every scenario below (US1..US5), including a store commit failure on the request record (nothing sent, provider call count 0), with ScriptedModelProvider (isMock) over MemoryWorkspaceStore; build and run against the stubs; save the failing run to .autonomy/evidence/MG-593/red-phase.log
- [X] T004 Implement request building `llmPlanRequest` (system: planner role + `mgl::modelReference()`; user: `planBriefText(base)` + fixed structural rules; repair adds reason codes) and `requestDigest` (SHA-256 of canonical JSON) in src/orchestration/llm_song_plan.cpp
- [X] T005 Implement `extractMgl` (fenced block or `MGL` header line; empty -> nullopt) and `checkLlmPlanReply` (64 KiB bound `plan.llm.too_large`, `mgl::checkPlan`, mapping to PlanDraft, `plan.llm.no_sections`, `validatePlanDraft` errors; reasons bounded to 20 x 300 bytes) in src/orchestration/llm_song_plan.cpp

## Phase 3: User Story 1 - model proposes the plan (P1)

**Independent test**: valid scripted reply -> proposal stored before return, provenance complete.

- [X] T006 [US1] Implement `SongSessionPlanner::begin` (read-only refused `ws.service.read_only`; one transaction: plan.llm.request event; returns PlanAsk) in src/orchestration/llm_song_plan.cpp
- [X] T007 [US1] Implement `receive` for valid replies (blobs for MGL and draft JSON, plan.llm.result status proposed with provenance; commit before return) and `run` in src/orchestration/llm_song_plan.cpp
- [X] T008 [US1] Implement `history()` and `PlanAttemptView` folding in src/orchestration/llm_song_plan.cpp

## Phase 4: User Story 2 - repair once or refuse with reasons (P1)

- [X] T009 [US2] `receive` for invalid replies: turn 1 -> record turn-2 request event and return NeedsRepair with the repair request; turn 2 -> result refused with reasons; provider failure -> result provider_failed (kind, code), no repair, in src/orchestration/llm_song_plan.cpp

## Phase 5: User Story 3 - approve and start tasks (P1)

- [X] T010 [US3] Implement `adoptAndStart` (person only `orch.llmplan.not_permitted`; `orch.llmplan.unknown`, `orch.llmplan.not_proposed`, `orch.llmplan.adopted`; PlanEditor::save; plan.llm.adopted event with edited flag; PlanEditor::start; GuidedMode::decidePlan approve for guided; root tasks queued -> ready by system) in src/orchestration/llm_song_plan.cpp
- [X] T011 [US3] Implement `provenanceOf(plan)` in src/orchestration/llm_song_plan.cpp

## Phase 6: User Story 4 - offline only on visible fallback (P2)

- [X] T012 [US4] Implement `planOffline` (refuse `orch.llmplan.fallback_not_shown` unless shown and reason non-empty; MG-203 `planComposition` -> `mgl::formatText` -> same check; result offline_fallback with reason; no provider) in src/orchestration/llm_song_plan.cpp

## Phase 7: User Story 5 - reopen never resends (P2)

- [X] T013 [US5] `history()` marks a request without result as uncertain; check reopens the service over the same store and asserts no provider call in src/orchestration/llm_song_plan.cpp

## Phase 8: Polish

- [X] T014 Release build + `ctest -R ^core\.llm_song_plan$`, core-only Release build + test; logs in .autonomy/evidence/MG-593/
- [X] T015 Regression: `ctest -R "plan_editing|guided_mode|session_service|composer_brief|offline_fallback"` Release; log in .autonomy/evidence/MG-593/
- [X] T016 Evidence README (.autonomy/evidence/MG-593/README.md): sequencing divergence, mocks labelled, real run pending MG-606/MG-607, MG-466 divergence status
- [X] T017 Record the MG-466 divergence closure (planning half; generation half in MG-592) in .autonomy/evidence/MG-593/README.md only (no shared doc edits)

## Optional real validation (not in this feature)

- MG-606/MG-607: one approved real Claude and local Qwen plan request within the owner cap.

## Dependencies

T001-T003 -> T004/T005 -> US1 -> US2 -> US3 -> US4 -> US5 -> Polish. Single file; no parallel tasks.

## Phase 9: Convergence

- [X] T018 Align the spec clarification on model-supplied fields with the implemented rule (model: title, tempo, metre, sections, key only when the person left it empty) and note it in .autonomy/evidence/MG-593/README.md per spec Clarifications Q1 (contradicts)

## Follow-up (research mismatch item 11b, 2026-12-03; defect fix, no Spec Kit run)

- [X] F001 Supersedes the T018 rule for tempo and metre: an accepted plan's TEMPO and METER no longer replace the
  brief's. A difference is a `PlanDivergence` (brief and plan value) stored with the `plan.llm.result` / repair event
  before display, shown with the proposal (studio status, flow snapshot note) and adopted only by the person's choice
  (`adoptPlanValue` on the reviewed draft); `plan.llm.adopted` records each divergence with `adopted`. Test
  `core.llm_song_plan_divergence`; the `core.llm_song_plan` assertion now expects the brief tempo kept. Evidence
  .autonomy/evidence/MG-593/fix-11b-red.log and fix-11b-green.log. spec.md/plan.md unchanged (stale-evidence rule).
