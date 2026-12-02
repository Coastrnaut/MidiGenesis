# Implementation Plan: MG-593 LLM planning in song sessions

**Branch**: `593-mg-593-llm-planning-in-song-sessions` (worktree branch) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Sequencing divergence**: built before MG-592 (its declared predecessor) because MG-592's flow needs this engine; MG-585..MG-591 run in parallel and are reached through seams (provider supplier, fallback announcement).

## Summary

One new Qt-free core unit, `orch::SongSessionPlanner` (`include/midigenesis/orchestration/llm_song_plan.h`, `src/orchestration/llm_song_plan.cpp`), over existing durable authorities (no migration, additive events only):

1. **Ask** (`begin` / `receive`, plus the synchronous `run`): build the request from the person's plan base (minimized brief text, `planBriefText`) and the MG-163 MGL model reference; record a `plan.llm.request` event (attempt, request digest, brief hash, provider label) in one store transaction **before** returning the request to send; the caller sends it through the provider chain it was given (MG-482 chain: validation, audit, privacy, budget, consent; persistent audit/budget when bound). The planner never constructs providers.
2. **Check**: extract MGL (fenced block or from the `MGL` header line), bound 64 KiB, `mgl::checkPlan` (load + preview diagnostics), map onto `PlanDraft` (title -> name, key, first tempo, first metre, sections label/bars; the person's prompt, genre, mood, target, instruments, constraints and enabled kinds kept), `validatePlanDraft`. Errors become bounded reasons.
3. **Repair**: at most one repair turn (second request names the reason codes); provider failures never repaired.
4. **Persist before display**: the outcome is one `plan.llm.result` event: `proposed` (MGL blob + draft blob hashes, provenance), `refused` (reasons), `provider_failed` (failure kind/code) or `offline_fallback` (announced reason). Only after the commit is the outcome returned.
5. **Offline only on visible fallback**: `planOffline(base, briefHash, FallbackAnnouncement)` refuses unless `shown && !reason.empty()`; then the MG-203 lead composer (`planComposition`) builds the plan, formatted with `mgl::formatText`, and goes through the same check and persistence with source `offline_fallback`.
6. **Approve and start** (`adoptAndStart`): person only; loads the proposal, refuses a second adoption, `PlanEditor::save` (user) of the reviewed draft, `plan.llm.adopted` event (proposal event, plan id, revision hash, proposed hash, edited flag), `PlanEditor::start` (MG-359 session), `GuidedMode::decidePlan(Approve)` for guided sessions, root tasks queued -> ready by the system.
7. **Read back**: `history()` lists attempts (request, result, adoption; uncertain = request without result); `provenanceOf(planId)`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (CI VS 2022: constants compared with static_assert)
**Primary Dependencies**: mg_core orch (MG-452 PlanEditor, MG-359 SessionService, MG-367 GuidedMode, MG-203 lead composer), mgl (checkPlan, formatText, modelReference), ai (ModelProvider contract, ScriptedModelProvider for tests), ws (store transactions, blobs, events, content hashes)
**Storage**: existing `events` and blob store (kind brief for MGL and draft JSON); no schema migration
**Testing**: `core.llm_song_plan` (Qt-free, memory store, scripted mock providers labelled mock): valid plan + provenance; repair once; refused with reasons; provider failure no repair; oversize; no-MGL; MGL errors; range errors; write-ahead before send (store failure -> nothing sent); offline refused without announcement / accepted with it; adopt (person only, once, edited flag, session graph == preview, guided approval, root tasks ready); reopen lists uncertain request and sends nothing; read-only refusals
**Target Platform**: Windows x64, all presets including core-only
**Project Type**: desktop app core library
**Performance Goals**: not measured (no timing benchmarks)
**Constraints**: core Qt/network free; event payload <= 16 KiB; no raw replies stored
**Scale/Scope**: one attempt = at most 2 sends

## Constitution Check

- I Native toolchain: C++20/MSVC/CMake only. PASS
- II Local-first: core unit has no network; providers injected; offline default kept; offline plan requires announced fallback (owner Round 4 amendment). PASS
- III Optional integrations: provider via existing factory chain. PASS
- V Test-first: red log before implementation in `.autonomy/evidence/MG-593/`. PASS (planned)
- VI Honest: mocks labelled, real run pending MG-606/607. PASS
- VII Privacy: minimized brief payload, no raw replies, no credentials. PASS
- Studio 2.0 durability: write-ahead request, result persisted before display, no auto resend, person-only approval. PASS

## Project Structure

```text
specs/593-mg-593-llm-planning-in-song-sessions/
├── plan.md  research.md  data-model.md  quickstart.md  contracts/llm-song-plan.md  tasks.md
include/midigenesis/orchestration/llm_song_plan.h   (new)
src/orchestration/llm_song_plan.cpp                  (new, globbed into mg_core)
tests/core_standalone/llm_song_plan_check.cpp        (new)
tests/round4_ai_song.cmake                           (new, included from tests/CMakeLists.txt)
.autonomy/evidence/MG-593/                           (logs)
```

**Structure Decision**: one core unit plus one check; the GUI wiring is MG-592.

## Complexity Tracking

None.
