# Implementation Plan: MG-373 Parallel role execution

**Branch**: worktree branch (spec dir `373-mg-373-parallel-role-execution`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/orchestration/parallel_roles.h` + `src/orchestration/parallel_roles.cpp`
(mg_core; std::thread workers, no Qt, no network):

- `SharedBudget` (thread-safe, one mutex): limits {calls, tokens, wall ms; 0 = unlimited}; `reserve(worstCaseTokens)`
  -> `Ticket` or `orch.parallel.budget_calls|budget_tokens|budget_time|cancelled`; `settle(ticket, actualTokens)`
  (reported tokens replace the reservation; unknown keeps it); `cancel()`; `usage()`. Clock injected (ms).
- `SharedBudgetProvider` (`ai::ModelProvider` decorator, one per worker): every `send` reserves one call and
  `inputEstimate + req.maxTokens` tokens first; refusal returns a `LimitExceeded` failure with code
  `budget.shared_exhausted` without calling the inner provider; usage is settled from the response. Because the MG-174
  tool loop calls `send` once per turn, every tool-loop turn is one charged call (FR-008).
- `RoleJob {key, task, role, kind (analysis|generation), scope (MG-362 IngestScope), work}` where
  `work(const ws::Snapshot& base, SharedBudget&) -> Result<Json>` returns the MG-362 role result document; errors with
  code `budget.shared_exhausted` / `orch.parallel.cancelled` map to those outcomes.
- `runParallelBatch(service, ids, plan, base, jobs, budget, options)`:
  1. Validation before any work: 1..16 workers (`orch.parallel.workers`), unique keys (`orch.parallel.duplicate`), keys
     in the plan (`orch.parallel.unknown_key`), pairwise `TaskGraph::independent` (`orch.parallel.dependent`).
  2. Workers take jobs by an atomic index; each job runs on its own copy of the immutable base score and ingests its
     result with `ingestRoleResultJson` (pure). Results are kept by job index.
  3. Single writer (the calling thread, after join) walks jobs in plan order: analysis -> findings only; generation
     accepted -> overlap check (`overlapCells`, whole-song footprints overlap everything) against earlier merged
     footprints; disjoint -> `storeIngestedCandidate` + apply its patch to the cumulative merged score with
     `checkNotePatch`; overlapping -> stored as its own candidate, outcome conflict with cells and the earlier key.
  4. When at least one result merged and main's head is still `base.token`, the merged score is stored with
     `ws::saveCandidate` on draft branch stem `parallel/<first-key>` (never main); otherwise `baseMoved` is reported.
  5. `BatchReport{jobs (plan order), mergedBranch/revision/hash, baseMoved, budget usage}`; `digest()` = SHA-256 of
     the deterministic content (keys, outcomes, result hashes, cells, merged content hash) used by the determinism test.

Interfaces: [contracts/parallel-roles.md](contracts/parallel-roles.md).

## Technical Context

C++20 MSVC /W4 /WX; std::thread, std::mutex, std::atomic. Dependencies: MG-358 TaskGraph, MG-362 ingestion, MG-363
candidate store, MG-329 saveCandidate, MG-174 tool loop, MG-485 ledger (concurrency test). Storage: candidates,
draft branches and events only; writes happen only on the calling thread after the workers joined (single writer).
Tests: Qt-free `core.parallel_roles_standalone`
(`tests/core_standalone/parallel_roles_check.cpp`): determinism over 1/2/8 workers and random delays (10 runs),
conflict matrix (cell, whole track, chord bar, whole song), dependent/duplicate refusal, budget sharing (calls 1/2/5,
tokens, time, cancel), tool-loop turn counting with a scripted tool-using mock, durable ledger concurrency through
`PersistentBudgetProvider` on one memory store, main unchanged.

## Constitution Check

II Qt-free core: pass. III no hidden spend: shared and durable budgets enforced before send; pass. V test-first: red
log before implementation; pass. Studio 2.0 single writer and draft-only: pass (main never written; candidates on draft
branches). VI: mock providers only.

## Project Structure

```text
include/midigenesis/orchestration/parallel_roles.h, src/orchestration/parallel_roles.cpp
tests/core_standalone/parallel_roles_check.cpp           core.parallel_roles_standalone
docs/round3/research/mg-373-parallel-role-execution.md    source S743 (reuses S580)
.autonomy/evidence/MG-373/
```
