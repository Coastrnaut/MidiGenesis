# Implementation Plan: MG-322 Workspace service API

**Branch**: `worktree-agent-a96623e3bc1ab1894` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the Qt-free workspace service to the mg_core `workspace` module: a storage port (`WorkspaceStore`,
`StoreReader`, `StoreTransaction`) that the MG-323 SQLite adapter implements, a thread-safe in-memory reference store,
the `WorkspaceService` (create, open, snapshot, stage, commit, restore, branches, history, checkpoints) with one
compare-and-commit path, caller permissions and lock checks reusing `orch::lockViolations`, and a shared JSON command
contract (`executeCommand`) used by every front end with a host-bound caller. An architecture check script proves no
GUI/CLI/MCP source accesses a database directly.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (`workspace/ids.h`, `utc_time.h`, `schema.h`, `envelope.h`, `blob_store.h`,
`content_hash.h`, `orchestration/state.h`, `core/json.h`)
**Storage**: storage port only; in-memory reference store (persistence is MG-323)
**Testing**: `core.workspace_service_standalone` (core-only preset too), `governance.workspace_access` +
`governance.workspace_access_negative` (Python, `-I`)
**Target Platform**: Windows x64; core is portable C++
**Project Type**: library module in mg_core
**Performance Goals**: not a goal of this feature (in-memory store copies state per transaction)
**Constraints**: no Qt, no network, no filesystem in core; stale check inside the write transaction; caller bound by host
**Scale/Scope**: 3 headers, 3 sources, 1 core test, 1 script + negative fixture

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets only |
| II Qt-free deterministic core | Pass: service and commands are in mg_core, no Qt/network; injectable clock and IdGenerator |
| III Modular engines | Pass: storage port isolates the adapter (MG-323) |
| V Test-first | Pass: red build logged before implementation |
| VI Honest | Pass: in-memory store is labelled a reference store; front-end wiring is later (MG-327) |
| VII Privacy | Pass: no credentials/paths stored; caller identity never taken from payload |
| Studio 2.0 durable composition / human control | Pass: one commit path, stale refusal, locks, agents cannot touch main or locks |

Post-design re-check: unchanged, pass.

## Thread and transaction boundaries

- `WorkspaceStore::write()` returns the only write transaction (single writer; a second concurrent `write()` waits up
  to the busy timeout and then fails `ws.store.busy`). Nothing is visible until `commit()`; destruction without commit
  rolls back.
- `WorkspaceStore::read()` returns a consistent snapshot unaffected by later commits.
- The service performs the stale check, lock check and all writes of one commit inside one write transaction.
  Validation that needs no storage (envelope invariants, text bounds, permissions) runs before the transaction.
- The service object itself is not internally synchronized beyond the store; MG-324 adds the writer thread queue.

## Project Structure

```text
include/midigenesis/workspace/store.h       storage port + records + MemoryWorkspaceStore
include/midigenesis/workspace/service.h     WorkspaceService, Actor, ChangeRequest, Snapshot, ...
include/midigenesis/workspace/commands.h    shared JSON command contract
src/workspace/store.cpp, service.cpp, commands.cpp
tests/core_standalone/workspace_service_check.cpp
scripts/workspace_access_check.py
tests/fixtures/workspace/access_negative/src/gui/direct_db.cpp.txt   (negative fixture, not compiled)
tests/CMakeLists.txt
```

## Complexity Tracking

None. The in-memory store copies its state per write transaction for simplicity (reference store, tests only).
