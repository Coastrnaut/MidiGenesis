# Implementation Plan: MG-384 Selective merge

**Branch**: `worktree-agent-aec94cfe4f4226745` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/workspace/selective_merge.h` / `src/workspace/selective_merge.cpp`:

- `mergeEnvelopes(base*, current, incoming, scope)`: pure three-way merge by identity (MG-383 identities). Tracks first
  (header fields; additions; removals only when the current track is unchanged since the base), then notes in scope
  (track in scope and start in the region on any side), then chords / sections (when asked, by start in the region),
  constraints (when asked), then the plan (never merged: an incoming plan change is a `plan_not_merged` conflict). Rule:
  incoming unchanged or equal to current -> keep; current unchanged -> take incoming unless the current item (or its
  track, or a region lock) is locked -> `locked` conflict; otherwise `both_changed` / `delete_modify` / `add_add`
  conflict (current kept). Notes created on both branches after the fork with the same ID: the incoming note gets a new
  ID (`renumbered`). The merged score goes through `envelopeWithScore(current, ...)` (MG-328 plan rules, locks
  recomputed); a final `orch::lockViolations(current, merged)` must be empty (else `ws.merge.locked`).
- `applyMergeValue(envelope, kind, identity, value)`: the single item applier, shared with MG-385 resolution.
- `stageMerge(service, target, incoming, scope)`: resolves the target branch and the incoming side (branch, revision id
  or named version), finds the nearest common ancestor through one `RevisionGraph` read (`ws.merge.no_ancestor` when
  none or unreadable; `ws.merge.nothing` when incoming is an ancestor of the target head), reads verified content and
  calls `mergeEnvelopes`. Reads only.
- `commitMerge(person, staged, label)`: refuses `ws.merge.conflicts` while conflicts remain; otherwise the person's
  compare-and-commit through a new `DocumentBridge::merge(envelope, baseToken, parents, label, origin)` (kind merge,
  incoming revision as second parent, merge decision, origin = target branch -> MG-382 guard).

Studio: `StudioDocument::stageMergeFrom(source, scope)` / `commitStagedMerge(...)` and a "Merge from branch..." command
come with MG-385 (the conflict dialog); this feature provides the core contract and the bridge commit path.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX | **Dependencies**: workspace service (graph, snapshots, named versions),
document bridge, envelope, orchestration lock checks, region locks | **Storage**: none new; merge versions use the
existing revision_parents; no migration | **Testing**: `core.workspace_selective_merge_standalone` (rule table, scope,
kinds, locks, ID collisions, plan, no ancestor, nothing to merge, commit with two parents and graph check, conflicts
block, stale, wrong branch, 300-scenario independent oracle) | **Constraints**: no network; no history rewriting

## Constitution Check

I native: pass. II Qt-free core: pass. III modular (one header; bridge gains one method): pass. IV bounded (scope track
list <= 256): pass. V test-first: pass. VI honest: pass. VII privacy: pass (values and ids only). Human control: the
person commits; conflicts never auto-merged: pass. Post-design: pass.

## Thread and transaction boundaries

Staging: read snapshots on the store thread (graph, snapshots); no writes. Commit: one service transaction (version,
parents, decision, event) through the bridge.

## Project Structure

```text
include/midigenesis/workspace/selective_merge.h; src/workspace/selective_merge.cpp     (new, mg_core)
include/midigenesis/workspace/document_bridge.h + .cpp                                   (merge commit, generic submit)
tests/core_standalone/workspace_selective_merge_check.cpp; tests/workspace_alternatives.cmake
docs/round3/architecture/edit-paths.md (merge row: studio merge commit); docs/round3/research/mg-384-selective-merge.md
```
