# Implementation Plan: MG-380 Named versions

**Branch**: `worktree-agent-a2bcd5c1937cd151c` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Named versions are bookmarks: `WorkspaceService::nameVersion(revision, name, caller)` appends a `version.named` event
(subject = workspace id; payload: name, revision, content hash, actor) after re-reading the active set inside the
write transaction; `removeVersionName(name, caller)` appends `version.unnamed`. `namedVersions()` folds the events of
one snapshot into the active list (naming order); `findVersionName(name)` resolves case-insensitively;
`snapshotNamed(name)` returns the verified snapshot and refuses when the stored content hash differs from the recorded
one (`ws.version.content`). Name rules: trim ASCII spaces, 1..128 bytes, valid UTF-8, no control characters
(`normalizeVersionName`). Person only. No migration; no new port method (uses `eventsFor`).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (service, `eventsFor`, verified blob store, MG-377 content verification)
**Storage**: existing `events` table (append-only), subject = workspace id
**Testing**: `core.workspace_named_versions_standalone` (MemoryWorkspaceStore; restart by reopening the store; damage
via blob corruption hook); Qt `test_workspace_versions` slot `namesAfterReopen` (SQLite)
**Constraints**: Qt/network-free; ADR 0008 (writes in service.cpp only); names are labels (no paths, no secrets)
**Scale/Scope**: one indexed lookup per list; fold is linear in naming events

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| V Test-first | Pass: red build first |
| VI Honest | Pass: damage reported, never resolved to other content |
| VII Privacy | Pass: names are user labels; no paths/credentials accepted beyond the label rules |
| Studio 2.0 | Pass: append-only; the person decides; no history rewriting |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/service.h   (NamedVersion, kMaxVersionNameBytes, normalizeVersionName, nameVersion,
                                           removeVersionName, namedVersions, findVersionName, snapshotNamed)
src/workspace/service.cpp
tests/core_standalone/workspace_named_versions_check.cpp
tests/workspace_versions.cmake
tests/workspace_qt/test_workspace_versions.cpp (namesAfterReopen)
docs/round3/research/mg-380-named-versions.md
```

## Thread and transaction boundaries

Naming and removal run in one write transaction that re-reads the active set first, so concurrent naming is
serialized; listing and resolving read one snapshot.

## Fixture and oracle

Fixture: main with versions v1..v4, draft branch with v5; names "First idea" (v2), "Chorus works" (v3, then removed and
re-given to v4), "Sent to band 1 Dec" (v5), two names on one version. Oracle: hand-written expected active list
(name, version, content hash) after each step and after reopening.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Events keyed by workspace id | One indexed lookup, append-only, no migration | New `named_versions` table (migration owned by other agents) |
| Remove then name instead of rename | No silent change of meaning (S655) | In-place rename/move |
