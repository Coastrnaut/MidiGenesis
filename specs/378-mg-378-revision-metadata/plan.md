# Implementation Plan: MG-378 Revision metadata

**Branch**: `worktree-agent-a2bcd5c1937cd151c` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Every commit already writes a `revision.committed` event in the same transaction as the version. This feature extends
that payload (marker `"meta": 1`) with author type, role, base revision and base hash, result hash, merge parents,
restored target and optional provider details (profile id and model label), and adds a reader
`WorkspaceService::revisionMetadata(revision)` that combines the version record with its event via the existing
`StoreReader::eventsFor(subject)` (main, MG-359) and cross-checks them. `ChangeRequest` gains an optional
`ProviderRef provider` validated by `validateProviderRef` and accepted only for `agent_patch` and `approval`.
`restore()` records its target. No migration, no new table, no port change.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (MG-322 service, MG-377 graph, `eventsFor` from MG-359)
**Storage**: existing `events` table (payload <= 16 KiB, append-only, indexed by subject)
**Testing**: `core.workspace_revision_metadata_standalone` (MemoryWorkspaceStore, all presets); Qt test
`test_workspace_versions` slot `metadataAfterReopen` (SQLite)
**Target Platform**: Windows x64
**Performance Goals**: one revision read, one parent read and one indexed event lookup per metadata read
**Constraints**: Qt/network-free core; ADR 0008 (writes only in service.cpp); no credentials/transcripts/paths in
metadata; existing callers unchanged (provider optional)
**Scale/Scope**: payload grows by ~400 bytes per version

## Constitution Check

| Principle | Status |
|---|---|
| II Local-first core | Pass: core only, no network |
| V Test-first | Pass: red build recorded first |
| VI Honest | Pass: provider "unknown" when not recorded; derived metadata flagged |
| VII Privacy | Pass: profile ids and model labels only, validated against key-like/e-mail-like text; no transcript |
| Studio 2.0 | Pass: same compare-and-commit transaction; attribution for every accepted change |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/service.h     (ProviderRef, validateProviderRef, RevisionMetadata, revisionMetadata,
                                             ChangeRequest::provider, ChangeRequest::restoreTarget)
src/workspace/service.cpp                   (payload, validation, reader, restore target)
tests/core_standalone/workspace_revision_metadata_check.cpp
tests/workspace_versions.cmake              (register core test)
tests/workspace_qt/test_workspace_versions.cpp (metadataAfterReopen)
docs/round3/research/mg-378-revision-metadata.md
```

## Thread and transaction boundaries

Metadata is computed inside the commit write transaction from the re-read head (the base) and the encoded proposal
(the result), so it always matches what is stored. Reads use one snapshot (revision, parent and events).

## Fixture and oracle

All-operations fixture: create (root), manual_edit, lock_change, constraints, mgl-compile-shaped envelope commit
(kind mgl_compile), restore, undo, redo, draft branch with agent_patch (provider profile `prof_local_qwen`, model
`qwen/qwen3.8-27b`), approval on main with the same provider as source, merge. Oracle: a hand-written table of
(author type, role, operation, base = previous head, result = stored envelope hash, provider present?).

## Complexity Tracking

| Choice | Why | Simpler alternative rejected |
|---|---|---|
| Payload of existing event | No migration while concurrent agents add migrations | New `revision_meta` table (migration 0007+) |
| Cross-check on read | Detect damaged or mismatched metadata | Trust payload blindly |
