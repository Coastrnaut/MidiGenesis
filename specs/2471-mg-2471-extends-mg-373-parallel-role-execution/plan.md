# Implementation Plan: Transaction scope of concurrent edits (MG-2471)

**Branch**: `feat/r7-g136-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add one Qt-free core document, `mg.edit.transaction_scope/1`, that states for the `gui`, `cli`, `mcp` and `agent_batch`
surfaces the transaction unit, the serialization rule, the writable branches and the stale outcome, plus the MG-373 batch
rule. A check program drives the real workspace service (document bridge for `gui`, `Actor::cli` for `cli`, an agent actor
for `mcp`, `runParallelBatch` for `agent_batch`) concurrently over one in-memory store and proves every claim, then judges
four planted outcomes. No existing code path changes.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (mg::Json, workspace service, document bridge, MemoryWorkspaceStore, parallel roles)
**Storage**: none new (the check uses MemoryWorkspaceStore)
**Testing**: `mg_core_tests` program `edit_transaction_scope_check`, CTest `backlog.r8_198.ac01`; MG-373
`parallel_roles_check` keeps passing
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: library addition in mg_core (src/orchestration, picked up by the module glob)
**Performance Goals**: check runs 20 concurrent repetitions in well under the 300 s test timeout
**Constraints**: no Qt, no network, no provider, no file tools; no stored-format change; batch digests unchanged
**Scale/Scope**: one new header, one new source, one new check program, registration rows

## Constitution Check

- I/II Qt-free, offline, deterministic core: PASS (pure C++, statement is a constant document).
- V Proportionate verification: PASS (one targeted check with planted faults).
- Studio 2.0 single durable workspace service, stale refusal, transactional changes: PASS (stated and proved, not changed).
- Preserve fixtures: PASS (no golden or stored field changes).

Post-design re-check: PASS, unchanged.

## Project Structure

```text
include/midigenesis/orchestration/edit_transaction_scope.h   (new: editTransactionScope(), checkScopeStatement())
src/orchestration/edit_transaction_scope.cpp                 (new)
tests/core_standalone/edit_transaction_scope_check.cpp       (new)
tests/core/CMakeLists.txt                                    (registration backlog.r8_198.ac01)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  (row, if the core filter drops it)
tests/resources/generated/reference/interfaces/interface-index.json (regenerated for the new schema literal)
```

## Complexity Tracking

None.
