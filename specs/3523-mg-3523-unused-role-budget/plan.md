# Implementation Plan: Roles still working get the budget another role left (MG-3523)

**Branch**: `feat/mg-3521-3523` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The shared budget of the parallel role batch (MG-373) gains an opt-in per-role share mode for its two limited
dimensions, calls and tokens. Each job of the batch gets a first share (limit / jobs, the remainder one each in plan
order). Every reservation is checked against the job's share and then against the total, before the send. When a job's
work returns, its rest moves to the jobs not yet ended by the written rule. The batch report gains a `role_shares` block.
With the mode off nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new; mg_core only (no Qt, no network)
**Storage**: none (the block lives in the in-memory BatchReport and its JSON)
**Testing**: CTest; `core.parallel_roles_standalone` (tests/core_standalone/parallel_roles_check.cpp) gains share cases; mock adapter, no network
**Target Platform**: Windows x64 of record; Linux and macOS build the same Qt-free code
**Project Type**: library (mg_core orchestration)
**Performance Goals**: one extra map lookup per reservation under the existing mutex
**Constraints**: caps hard; no new outbound path; no resend; no switch; off by default; existing digests unchanged
**Scale/Scope**: batches of up to kMaxParallelWorkers workers and any number of jobs

## Constitution Check

- I. Native toolchains: C++/CMake only. Pass.
- II. Local-first, deterministic core: mg_core, no Qt, no network; the rule is integer arithmetic in plan order. Pass.
- III. Safe optional integrations: no provider path added; refusal before the send; no fallback or switch. Pass.
- IV. MIDI correctness: no MIDI change. Pass.
- V. Proportionate verification: one standalone check extended; targeted tests. Pass.
- VI. Honest claims: the fixed-vs-adaptive study is not run and not claimed. Pass.
- VII. Provenance/privacy: the block holds numbers, keys and role names only. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

```text
include/midigenesis/orchestration/parallel_roles.h   # share mode on SharedBudget, ShareHolderScope, ParallelOptions::roleShares, BatchReport::roleShares
src/orchestration/parallel_roles.cpp                 # reserve/settle share checks, finishShare, the move rule, report block, outcome mapping
tests/core_standalone/parallel_roles_check.cpp       # share cases (planted mock batch, direct SharedBudget cases)
```

## Design

1. `SharedBudget::enableRoleShares(keys)` (before any reservation; keys in plan order, unique) computes first shares per
   limited dimension. `ShareHolderScope` (RAII, per thread) names the job whose share the reservations of this thread use;
   `runParallelBatch` opens it around `job.work` when `ParallelOptions::roleShares` is on.
2. `reserve`: with shares on, after the cancel and time checks, the holder's share is checked (calls: share - used >= 1;
   tokens: share - settled - open >= want). No holder or an ended holder is refused. Refusal `budget.role_share`. Then the
   existing total checks. On grant both the holder's and the total usage are charged.
3. `settle` charges the holder of the ticket (the ticket carries its holder index).
4. `finishShare(key)` marks the job ended and moves its rest (per dimension) to the jobs not ended, by FR-005.
   `runParallelBatch` calls it when a job's work returns (any outcome, including an exception).
5. `SharedBudgetProvider` maps `budget.role_share` to a LimitExceeded failure with the same code; `outcomeForError` maps it
   to budget_exhausted.
6. `roleSharesJson()` builds the block; `runParallelBatch` stores it in `BatchReport::roleShares` (optional). The digest
   is not changed.

## Complexity Tracking

None.
