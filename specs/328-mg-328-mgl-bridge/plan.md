# Implementation Plan: MG-328 MGL bridge

**Branch**: `worktree-agent-adf6eb756eeebc91e` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/workspace/plan_bridge.h` / `src/workspace/plan_bridge.cpp`:
`planViewOf` (state, canonical plan text, detach reason), `sameMusic` (scores equal except lock flags and the plan
mirror), `compiledEnvelope` (attach plan + mirror), `compilePlan(DocumentBridge&, CompileRequest)` (existing compiler
via `orch::wb::loadPlan` over the head, commit kind mgl_compile against the previewed token), and the draft bundle
(`DraftBundle`, `latestDrafts`, `saveDraft` on the MG-322 checkpoint draft). `DocumentBridge` changes (MG-327 module):
`envelopeWithScore` removes the `mgl.plan` mirror when it detaches; `edit` keeps an attached plan attached for a
lock-only gesture (`sameMusic`).

Studio: `StudioDocument` gains `planView()`, `commitPlan(source, seed, baseToken, label, err)` (attached: `compilePlan`;
legacy: unchanged editor path), `saveDraft(key, text)` / `draft(key)`. `MglEditorPanel` (attached mode) records the
document token at preview, applies through `commitPlan`, shows a plan-state label ("Accepted plan", "Detached: <reason>",
"No accepted plan", plus "draft (not compiled)" when the text differs) and a "Save draft" button; `ComposerWorkbench::
loadPlanText` (attached) uses `commitPlan`. MainWindow (MG-327 block) restores the `mgl.source` draft into the editor
after attaching.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio only)
**Primary Dependencies**: MG-320 envelope (`attachPlan`, PlanState), MG-322 checkpoints, MG-327 DocumentBridge,
MG-159/162/293 compiler and workbench core (`mgl::checkPlan`, `orch::wb::loadPlan`, `planState`)
**Testing**: `core.workspace_plan_bridge_standalone` (all presets); Qt test `test_mgl_workspace` (attached editor,
workbench, draft restore); legacy `test_mgl_editor`, `test_composer_workbench` unchanged
**Constraints**: no new compiler; no automatic recompilation; mg_core Qt/network-free; draft <= 1 MiB, bundle <= 4 MiB

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| III Optional integration | Pass: attached mode only; legacy path unchanged |
| V Test-first | Pass: red log first |
| VI Honest | Pass: automated tests only |
| Studio 2.0 | Pass: explicit detach, no destructive recompile, draft separate from accepted plan |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/plan_bridge.h, src/workspace/plan_bridge.cpp        (new)
src/workspace/document_bridge.cpp                                                (mirror removal, lock-only keeps plan)
src/gui/document.h/.cpp                                                          (planView, commitPlan, drafts)
src/gui/mgl_editor.h/.cpp                                                        (attached apply, state label, Save draft)
src/gui/composer_workbench.cpp                                                   (attached loadPlanText)
src/gui/mainwindow.cpp                                                           (MG-327 block: restore draft)
tests/core_standalone/workspace_plan_bridge_check.cpp, tests/gui/test_mgl_workspace.cpp, tests/workspace_bridges.cmake
docs/round3/research/mg-328-mgl-bridge.md
```

## Complexity Tracking

| Choice | Why | Rejected alternative |
|---|---|---|
| Detach rather than explicit patches | Smallest faithful option allowed by the acceptance; the compiler has a patch layer but deriving patches from arbitrary note edits is new compiler logic | Generating MGL patches from manual edits (new compiler work, out of scope) |
| Mirror removal on detach | Prevents MG-293 paths from recompiling over hand edits | Leaving the mirror (workbench would keep proposing against a stale plan) |
