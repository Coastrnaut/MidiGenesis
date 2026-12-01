# Implementation Plan: MG-490 Audit persistence

**Branch**: `worktree-agent-afb2dbbf6867cc385` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Migration `0003_provider_audit.sql` (user_version 3) adds `provider_audit`: one append-only row per provider
exchange with the MG-180 fields (no transcript), an optional link to the MG-485 attempt, and a one-time link to the
musical result (result blob hash, optional candidate id, optional revision id). The storage port gains
`appendProviderAudit` (returns the sequence), `linkProviderAudit`, `providerAudit(seq)`, `providerAuditEntries(limit)`,
`providerAuditForSession(label)`, `providerAuditForResult(hash)` and `candidateExists(id)`. `ProviderAuditLog`
(`include/midigenesis/workspace/provider_audit.h`) validates entries (bounded labels, hex hashes, tool-name syntax,
redacted request id) and links. `ProviderAuditPort` (direct / writer queue) and the `PersistentAuditProvider`
decorator write each exchange; the factory gains an optional `persistentAudit` binding placed with the MG-180 audit
layer (layer `persistent_audit`, directly inside `audit`), which reads the MG-485 decorator's `lastAttempt()` when
both are bound.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace store/ids/writer queue/blob store, mg_core ai audit hashing (MG-180), MG-485 ledger; mg_workspace_qt; mg_qtsupport factory
**Storage**: migration 0003 (STRICT, RESTRICT foreign keys to provider_attempts, blobs, candidates, revisions; all indexed)
**Testing**: `core.provider_audit_standalone`, `test_provider_audit_sqlite` (restart + exact result link + candidate link + no text in rows), schema checks/oracles, `test_provider_factory`
**Constraints**: no Qt/network in core; append-only; never stores prompt/response/tool arguments
**Scale/Scope**: one row per exchange (thousands per song)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: log, port, decorator in mg_core |
| V Test-first | Pass: red build first |
| VI Honest | Pass: hashes are provenance, not replay; candidate creation is MG-363 (stated) |
| VII Privacy | Pass: no text, request id redacted, labels checked (S532: exclude secrets, record when/where/who/what) |
| Studio 2.0 | Pass: provenance independent of transcripts; through the store port / writer queue |

Post-design re-check: pass.

## Project Structure

```text
src/workspace/schema/0003_provider_audit.sql, cmake/MidiGenesisWorkspaceSchema.cmake, src/workspace/schema.cpp, include/midigenesis/workspace/schema.h
include/midigenesis/workspace/store.h, src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp
include/midigenesis/workspace/provider_audit.h, src/workspace/provider_audit.cpp
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp
tests/core_standalone/provider_audit_check.cpp, tests/workspace_qt/test_provider_audit_sqlite.cpp
tests/core_standalone/workspace_schema_check.cpp, tests/scripts/test_workspace_schema.py, tests/scripts/test_workspace_sqlite_oracle.py
tests/qt/test_provider_factory.cpp, tests/CMakeLists.txt
docs/round3/research/mg-490-audit-persistence.md, docs/guides/provider-operations.md
```

## Complexity Tracking

`candidateExists` is added to the read port because the candidates table has no store API yet (MG-363); the memory
store has no candidates and refuses candidate links, which is the honest behaviour until candidates exist.
