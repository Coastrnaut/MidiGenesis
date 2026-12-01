# Implementation Plan: MG-452 Plan editing

**Branch**: `452-mg-452-plan-editing` (worktree branch `worktree-agent-aa5f99a4c8f0de530`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free plan draft model and durable plan history in `mg_core` (`include/midigenesis/orchestration/plan_editing.h`,
`src/orchestration/plan_editing.cpp`): the structured brief, ordered sections and enabled kinds of work; validation
into field diagnostics; a preview that builds exactly the task graph a session would receive (the MG-358 default song
plan, filtered by enabled kinds with transitive prerequisites); and person-only durable operations over the workspace
store - save (stale-checked against the head revision hash), reject, create alternative, list/load (hash verified) and
start (MG-359 `SessionService::create` with the previewed graph). Storage is append-only: brief blobs (canonical JSON
`mg.plan.draft/1`) and `plan.revision` / `plan.decision` events whose subject is the workspace id. No schema
migration. The undocked Qt `PlanEditorPanel` edits a draft in memory (typing writes nothing), previews on request and
calls the core operations on explicit buttons.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only.

**Primary Dependencies**: MG-358 `planSongDag`/`TaskGraph`; MG-359 `SessionService`; MG-322 `WorkspaceService`
(store, workspace id, read-only); MG-321 content-addressed blobs (`BlobKind::Brief`); MG-318 id generator (event ids).

**Storage**: workspace store events + blobs only (no migration). Event payloads hold ids, hashes, names and decisions;
the draft content lives in the blob.

**Testing**: `core.plan_editing` (Qt-free, every preset): validation matrix (each field, warnings vs errors), preview
oracle (bar ranges, estimate 40 s for 20 bars at 120 BPM 4/4, task keys equal `planSongDag`, disabled-kind graph with
transitive edges hand-listed), save/stale/reject/alternative/start, person-only refusals, read-only refusals, reopen
(new service over the same store) lists identical, tampered blob reported damaged, no versions/sessions/attempts
created by editing, 64-section timing bound. `test_plan_editor_panel` (Qt offscreen): accessible names, keyboard
focus chain, typing stores nothing, preview text, save/reject/alternative/start through the panel, problems as text.

**Target Platform**: Windows x64. **Project Type**: core extension + Qt widget.

**Performance Goals**: validate+preview of 64 sections < 50 ms (measured in the check).

**Constraints**: Qt-free core, no network, no provider; agents/system refused; plan records never contain credentials.

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first, Qt-free core | Pass: pure core + store; panel in mg_gui. |
| III Safe integrations | Pass: no provider, network or transcript path. |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest claims | Pass: duration labelled an estimate from the plan. |
| VII Provenance | Pass: S810 registered, S310/S680 reused. |
| Studio 2.0 (single workspace authority, person decisions, no request on reopen) | Pass: plan records in the workspace store; start creates the session through the existing service; nothing is dispatched. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/plan_editing.h, src/orchestration/plan_editing.cpp
src/gui/plan_editor_panel.{h,cpp}
tests/core_standalone/plan_editing_check.cpp, tests/composer_review.cmake (new, included from tests/CMakeLists.txt)
tests/gui/test_plan_editor_panel.cpp
docs/round3/research/mg-452-plan-editing.md, docs/research/{sources.json,source-register.md}, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Validation and preview are pure. Each durable operation is one store write transaction (single writer); the head
check for save happens inside that transaction. Start = session transaction (existing) then one decision transaction.
The panel runs on the UI thread; operations are bounded and local (no provider work).

## Divergence note (for the lead)

MG-451 (plan card) and MG-447 (structured brief) are being implemented in another worktree and are not on main. This
feature defines its own `PlanBrief` fields (prompt, genre, mood, key, tempo, metre, duration, instruments,
constraints) and does not touch brief, quick-start, template, prompt-history or plan-card files. Seam to reconcile at
merge: map the MG-447 brief into `PlanBrief` (or replace `PlanBrief` with it) and let the MG-451 plan card open the
plan editor. Test registration lives in a new `tests/composer_review.cmake` to avoid a shared file.

## Complexity Tracking

None. A second graph builder is avoided: the filtered graph is derived from `planSongDag`.
