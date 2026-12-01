# Implementation Plan: MG-381 Branch creation

**Branch**: `worktree-agent-a2bcd5c1937cd151c` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

The existing `WorkspaceService::createBranch(name, kind, from, caller)` (MG-322) becomes a thin wrapper over a private
`branchAt` that, in one write transaction: refuses names equal ignoring ASCII case; resolves the source (revision id or
branch head); verifies the source content by decoding it through the verified blob store (`loadEnvelope`); inserts one
branch record whose head and fork point are the source version; and appends one `branch.created` event that records
the source version, its content hash and its origin (source branch id and head token, or the version name). A new
`createBranchFromVersion(name, kind, versionName, caller)` resolves a named version (MG-380) and refuses when its
recorded content identity no longer matches (`ws.version.content`). Nothing else is written: no blob, no head, no
version, no name. No migration.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (service, MG-377 graph, MG-379 undo state, MG-380 names, blob stats)
**Storage**: existing `branches` and `events`; no migration
**Testing**: `core.workspace_branch_creation_standalone` (MemoryWorkspaceStore; before/after "world" snapshots of heads,
histories, undo states, names and blob stats); Qt `test_workspace_versions` slot `branchFromRetainedRevision` (SQLite)
**Constraints**: ADR 0008 (branch records written only by the service); edit-path inventory row for the new entry
**Scale/Scope**: O(branches) name check; one verified decode of the source version

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass |
| V Test-first | Pass: red build first |
| VI Honest | Pass: damaged sources refused |
| VII Privacy | Pass: records ids, hashes and the person's names only |
| Studio 2.0 | Pass: alternatives isolated from main; no history rewriting; shared content |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/service.h    (createBranchFromVersion; private branchAt)
src/workspace/service.cpp
tests/core_standalone/workspace_branch_creation_check.cpp
tests/workspace_versions.cmake
tests/workspace_qt/test_workspace_versions.cpp (branchFromRetainedRevision)
docs/round3/architecture/edit-paths.md     (row for the named-version entry point)
docs/round3/research/mg-381-branch-creation.md
```

## Thread and transaction boundaries

Name check, source resolution, content verification, branch insert and event append share one write transaction; a
failure anywhere stores nothing.

## Fixture and oracle

main v0..v3, named version "Bridge idea" = v2, draft branch with one edit. Cases: from v1 (id), from v0 (empty
start), from "bridge IDEA" (name), from "draft" (branch head). Oracle: expected head per case plus the invariant that
the captured world (heads, histories, undo states, names, blob count/bytes) is identical before and after.

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Separate entry for named versions | A branch name can never be mistaken for a version name | Prefix syntax in `from` |
| Case-insensitive branch names | Avoid confusable alternatives | Exact-match uniqueness (existing behaviour) |
