# Implementation Plan: MG-329 Workbench bridge

**Branch**: `worktree-agent-adf6eb756eeebc91e` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/workspace/workbench_bridge.h` / `src/workspace/workbench_bridge.cpp`:

- `candidateEnvelope(head envelope, wb::Preview)`: the candidate's envelope (plan from the candidate's `mgl.plan`
  attached via MG-328 `compiledEnvelope`; without a plan, `envelopeWithScore`).
- `previewOnWorkspace(service, head snapshot, proposal, options)`: runs the unchanged MG-293 `wb::preview` on the head
  score, builds the candidate envelope, computes the preview hash and (when writable) persists it: new draft branch
  `workbench/<proposal>-<base sequence>[-n]` forked at the head revision and one `agent_patch` commit by
  `agent:workbench`. Returns a `WorkbenchPreview` record.
- `loadCandidate(service, record)`: hash-verified candidate envelope from storage.
- `acceptPreview(DocumentBridge&, record, label)`: loads the candidate, verifies the preview hash, commits it to the
  bridge branch as `approval` against the record's base token, verifies the committed envelope hash.

Studio: `StudioDocument::workspaceService()` exposes the service for bridges (attached only) and
`acceptWorkbenchPreview(record, label, err)`. `ComposerWorkbench` in attached mode: compare calls `previewOnWorkspace`
(keeps `preview_` for the existing compare view and adds "Preview hash: <hash> (saved as candidate | not saved)"),
approve calls `acceptWorkbenchPreview`, candidate audition loads the persisted candidate (hash verified). Legacy mode
unchanged.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio only)
**Primary Dependencies**: MG-293 workbench core, MG-320 envelope hash, MG-322 service (branches, agent rules),
MG-327 DocumentBridge, MG-328 compiledEnvelope
**Testing**: `core.workspace_workbench_bridge_standalone` (all presets); Qt test `test_workbench_workspace`; legacy
`test_composer_workbench` unchanged
**Constraints**: candidates never on main without the person's approval; no network; offline proposals only

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| V Test-first | Pass |
| VI Honest | Pass: automated only |
| VII Privacy | Pass: branch names hold proposal ids and sequences only |
| Studio 2.0 | Pass: candidates persisted before shown; approval through the single commit path |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/workbench_bridge.h, src/workspace/workbench_bridge.cpp       (new)
src/gui/document.h/.cpp                                                                  (workspaceService, acceptWorkbenchPreview)
src/gui/composer_workbench.h/.cpp                                                        (attached compare/approve/audition)
tests/core_standalone/workspace_workbench_bridge_check.cpp, tests/gui/test_workbench_workspace.cpp
tests/workspace_bridges.cmake, docs/round3/research/mg-329-workbench-bridge.md
```

## Complexity Tracking

| Choice | Why | Rejected alternative |
|---|---|---|
| One draft branch per preview | Uses existing branch/revision tables; durable, inspectable, never touches main | New candidate tables in the storage port (orchestration phase MG-357+) |
