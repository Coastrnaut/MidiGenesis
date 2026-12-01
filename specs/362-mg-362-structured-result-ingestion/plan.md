# Implementation Plan: MG-362 Structured result ingestion

**Branch**: worktree branch (spec dir `362-mg-362-structured-result-ingestion`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free core module and one thin MCP adapter. Nothing new is sent, stored on a branch or approved.

1. **Result ingestion** (`include/midigenesis/orchestration/result_ingestion.h`, `src/orchestration/result_ingestion.cpp`, mg_core).
   - `roleResultSchema()`: the published `mg.role.result/1` JSON Schema (wire-safe subset; ranges re-checked in code because the provider subset drops numeric bounds, S068).
   - `ingestRoleResult(base, scope, request, response)`: layer 1 is MG-489 `ai::isolateResponse` on the exact request/response; layer 2 is MG-173 `ai::parseStructuredReply` + `ai::validateJsonSchema`; layer 3 is `ingestRoleResultJson` (semantic).
   - `ingestRoleResultJson(base, scope, value)`: parses the patch (`NotePatch`), checks ranges, tracks, ids, duplicates, applies it to a copy of the base (fresh stable ids via `Composition::allocateId`), computes the MG-206 coordinator `footprintBetween` of base and candidate, checks every touched note span and every footprint cell against the scope, runs the MG-202 `orch::lockViolations` invariant, and returns accepted / summarized / quarantined with a deterministic result hash (SHA-256 of the canonical patch JSON).
   - `roleResultValidator(base, scope)`: an `ai::SemanticValidator` so `ai::requestStructured` repair turns use the same semantic rules (returns the first issue as `code path`, never model text).
   - `patchBetween(base, candidate)`: the exact note patch between two scores by stable id (used for tool-produced candidates and by MG-363).
   - `ingestToolRun(song, baseSnapshot, scope, offeredTools, transcript, staged)`: every assistant tool call goes through `ai::isolateResponse` with a request that offers exactly `offeredTools` (unexpected tool, input bounds, input schema, injection); every tool result goes through `ai::isolateResponse` as text (size, encoding, injection); every staged candidate is loaded with MG-329 `ws::loadStoredCandidate` (hash verified), its branch must be a draft branch (never main), its first parent must be the task base revision and its base token must equal the task base token, and `patchBetween(base, candidate)` must pass the same semantic checks. Any issue quarantines the whole run (FR-014) and every staged candidate is withheld.
   - `recordIngestion(store, ids, task, outcome, at)`: appends one `task.result` event (subject = task id) with outcome, counts, issue codes/paths, result hash, footprint description and staged revision ids; no model text (FR-012).
2. **MCP adapter** (`include/midigenesis/mcp/role_ingestion.h`, `src/mcp/role_ingestion.cpp`, mg_mcp): converts an MG-361 `RoleToolRun` + `ai::ToolLoopResult` into the core call (staged proposals become `StagedCandidateRef`s), and treats `RoleToolRun::mainChanged` as a quarantine issue.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.
**Primary Dependencies**: mg_core ai (MG-489 isolation, MG-173 structured), orchestration (MG-202 state, MG-206 coordinator footprint), workspace (MG-322 service, MG-329 shared candidate storage), core score/json/sha256; mg_mcp (MG-361 role tools) for the adapter.
**Storage**: none new. The optional outcome record is an append-only event through the existing `StoreTransaction::appendEvent` (no migration, no store-port change).
**Testing**: `tests/unit/test_result_ingestion.cpp` (QtTest, mg_core): >= 20 invalid fixtures, accepted candidate equals an independently built oracle, determinism, no-mutation (branch heads and main hash unchanged), event holds no fixture text. `tests/unit/test_mcp_role_ingestion.cpp` (QtTest, mg_mcp): scripted mock tool loop with the MG-361 bridge: valid proposal staged, lock-breaking proposal quarantines the run, unoffered tool quarantines, main unchanged. `tests/core_standalone/result_ingestion_check.cpp` (Qt-free, `core.result_ingestion`).
**Target Platform**: Windows x64, Qt-free core build included.
**Performance Goals**: bounded by the isolation limits and `kMaxPatchOps` (512 operations); linear in score size.
**Constraints**: offline; mock providers only and labelled mock; no execution of model content; no branch writes; core never links Qt or network.
**Scale/Scope**: one task result or one tool run per call.

## Constitution Check

- II (local-first, deterministic core): mg_core only, deterministic, no network. **Pass.**
- III (safe optional integrations): tool-produced changes stay staged proposals; ingestion never commits or approves. **Pass.**
- IV (MIDI correctness): pitch 0..127, velocity 1..127, duration >= 1 enforced in code. **Pass.**
- V (test-first): red phase logged before implementation. **Planned.**
- VII (privacy): outcome events hold codes, counts, hashes and ids only. **Pass.**
- Studio 2.0 (durable composition, human control): accepted song only changes through the person's compare-and-commit approval. **Pass.**

Post-design re-check: pass (no new authority over the score; reuses the existing validators instead of duplicating them).

## Project Structure

```text
include/midigenesis/orchestration/result_ingestion.h, src/orchestration/result_ingestion.cpp
include/midigenesis/mcp/role_ingestion.h, src/mcp/role_ingestion.cpp
tests/unit/test_result_ingestion.cpp, tests/unit/test_mcp_role_ingestion.cpp
tests/core_standalone/result_ingestion_check.cpp (+ tests/CMakeLists.txt: core.result_ingestion)
docs/round3/research/mg-362-structured-result-ingestion.md; docs/research/sources.json + source-register.md (S630, S631); research-review inventory rows
```

## Complexity Tracking

None. The MCP adapter exists only because `mcp::RoleToolRun` lives in mg_mcp; the core function takes plain records.
