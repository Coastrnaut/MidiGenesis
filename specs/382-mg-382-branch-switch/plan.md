# Implementation Plan: MG-382 Branch switch

**Branch**: `worktree-agent-aec94cfe4f4226745` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core (`mg_core`):

- `include/midigenesis/workspace/branch_switch.h` (new): `resolveSwitchTarget(service, branch)` reads and verifies the
  target head and its MG-379 undo state on one call and refuses unknown (`ws.switch.unknown`) and archived
  (`ws.switch.archived`) branches; `pendingWork(service, branch)` lists, from one read snapshot, the unfinished sessions
  targeting the branch, their unfinished tasks, the pending proposals whose candidate belongs to those tasks and the
  latest checkpoint with its draft keys; `requireOrigin(activeBranch, origin)` is the single cross-branch guard
  (`ws.bridge.branch`, message names both branches; an absent origin passes = "branch unknown").
- `DocumentBridge`: `approve`, `commitEnvelope` take an optional origin branch and call the guard before the service;
  `branchId()` returns the bound branch id. `acceptStoredCandidate` and `acceptPreview` (workbench bridge) pass the
  origin; `WorkbenchPreview` gains `originBranch` set from the head it was computed on.
- `orch::CandidateRecord` gains optional `branch` (JSON member written only when present, so records stored before keep
  their bytes and hashes); `storeIngestedCandidate`, `storeStagedCandidate` and the MG-365 rebase set it from the base
  snapshot; `approveCandidate` passes it as the origin.
- `orch::SyncedDocument` remembers its home branch (the branch it was attached to = the session target) and the last
  head observed per branch; passes run only on the home branch, from the last head observed there.
- `include/midigenesis/timeline/selection_carry.h` (new): `carrySelection(selection state, target song)` keeps tracks,
  active track, notes and range by stable id (range via MG-435 `remapScope`), with dropped counts; `applyCarried`
  writes it into a `SharedSelection`.

Studio (`mg_gui`): `StudioDocument::switchBranch(name, selection*, error*)` stores the pending edit on the leaving branch
(refused on failure), cancels a transient preview, writes a manual checkpoint of dirty drafts on the leaving branch,
attaches a new bridge to the target, rebuilds autosave and checkpoint scheduler for the target, carries the selection
and emits `changed`. `activeBranch()`, `branchNames()`. `approve` / `acceptStoredCandidate` take the origin branch. The
composer session stores the origin branch with each proposal; the main window offers "Switch branch..." (Ctrl+Alt+B)
with an accessible list dialog and shows the active branch in the status bar.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio only)

**Primary Dependencies**: mg_core workspace (service, document bridge, workbench bridge, checkpoints), orchestration
(candidate store, edit sync), timeline (selection, range); mg_gui StudioDocument, ComposerSession, MainWindow

**Storage**: none new; no migration (origin recorded in existing JSON record and in memory values)

**Testing**: `core.workspace_branch_switch_standalone` (memory store; oracle written independently in the test):
round trip main -> alternative -> main with head/hash/undo equality; switch writes nothing (version, event, checkpoint
counts equal); unknown and archived refusals keep the active branch; pending-work listing per branch; cross-branch
refusal for the four approval paths on two branches with the same head (counts unchanged) and success on the right
branch; legacy records without origin still approvable under the stale rule; SyncedDocument: no pass on a foreign
branch, pass from the last observed head on return; selection carry vs an independent oracle over 1,000 seeded
selections. `test_studio_branch_switch` (Qt, real SQLite files): switch with a pending debounced edit (stored on the
leaving branch first), drafts checkpointed on the leaving branch and restored on return, injected save failure refuses
the switch, read-only switch writes nothing (file hash), composer/assistant approval on the wrong branch refused,
keyboard action and accessible names.

**Target Platform**: Windows x64 | **Project Type**: desktop app + Qt-free core | **Performance**: a switch reads one
snapshot of the target (no full history walk) | **Constraints**: no network; the switch writes no history record

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: guard, listing, carry in mg_core; no provider involvement |
| III Modular | Pass: one new header per concern; edit paths unchanged (approvals still go through the service) |
| IV Bounded input | Pass: branch names bounded by the service; listing limits 1,000 |
| V Test-first | Pass: red phase recorded before implementation |
| VI Honest | Pass: automated tests only; no usability claim |
| VII Privacy | Pass: messages name branch names and ids only |
| Studio 2.0 human control | Pass: switching never approves, rebases or dispatches |

Post-design re-check: pass.

## Interfaces

See [contracts/branch-switch.md](contracts/branch-switch.md) and [data-model.md](data-model.md).

## Thread and transaction boundaries

Everything runs on the store-owning (studio) thread. `resolveSwitchTarget` and `pendingWork` use read snapshots only.
The switch itself performs no store write; the flush of a pending edit is a normal MG-342 commit on the leaving branch
and the draft checkpoint a normal MG-343 checkpoint, both before the target is attached. The guard runs before the
service call, so a refused approval opens no write transaction.

## Project Structure

```text
include/midigenesis/workspace/branch_switch.h; src/workspace/branch_switch.cpp          (new, mg_core)
include/midigenesis/timeline/selection_carry.h; src/timeline/selection_carry.cpp        (new, mg_core)
include/midigenesis/workspace/{document_bridge,workbench_bridge}.h + .cpp               (origin guard)
include/midigenesis/orchestration/{candidate_store,edit_sync}.h + .cpp, conflict_resolution.cpp (origin, home branch)
src/gui/document.{h,cpp}, src/gui/composer_session.cpp, src/gui/mainwindow.{h,cpp}
tests/core_standalone/workspace_branch_switch_check.cpp; tests/gui/test_studio_branch_switch.cpp; CMake registration
docs/round3/architecture/edit-paths.md (approval rows note the origin guard); docs/round3/research/mg-382-branch-switch.md
```

## Complexity Tracking

None.
