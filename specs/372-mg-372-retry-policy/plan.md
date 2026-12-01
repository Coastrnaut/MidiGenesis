# Implementation Plan: MG-372 Retry policy

**Branch**: worktree branch (spec dir `372-mg-372-retry-policy`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core module `include/midigenesis/workspace/retry_policy.h` + `src/workspace/retry_policy.cpp` (mg_core), on
top of the MG-340/341 request journal (no schema migration: uses the `request_journal.retry_of` link, attempts, tasks
and events of migrations 0001/0005/0006):

- `classifyFailure(ProviderFailure)` -> `FailureClassification{cls, provenUnsent, incomplete, pauseReason}`; pure. Rules
  in [data-model.md](data-model.md). Reuses `mg::ai::decideFailover` (MG-493) for the paused class so the pause rule
  has one source.
- `decideRetryAction(cls, attemptNumber, limits)` -> `RetryAction`; pure.
- `RetryPolicy` (holds `RequestJournal&`, `RetryLimits`):
  - `chain(attempt)` / `attemptNumber(attempt)`: walk `retry_of` links (bounded by the hard maximum + 1 steps;
    a longer or cyclic chain is `ws.retry.chain`).
  - `onFailure(attempt, failure, usage, next)`: transaction 1 records the failure (dispatched -> failed / uncertain /
    cancelled; response state complete or incomplete; usage = known 0 when proven unsent), the task status
    (queued for an automatic retry, uncertain, interrupted for a pause, failed, cancelled) and one
    `attempt.retry_decision` event (codes and ids only). For `RetryNow` it then records the successor intent through
    `RequestJournal::recordIntent` (`retryOf` = the failed attempt; journal budget check unchanged). A budget refusal
    turns the step into `BudgetRefused`, sets the task failed and appends `attempt.retry_refused`. Never dispatches.
  - `explicitRetry(attempt, actor, next, acknowledge)`: person only; latest attempt of its chain only (no fork);
    hard maximum; failed (not incomplete) attempts -> new linked intent; uncertain / incomplete attempts -> MG-341
    `RequestJournal::resolve(Retry)` with the same acknowledgement rule.
  - `retryAfterPause(paused, ledgerAttempt, actor, digest)`: person only; links a journal intent to the MG-493
    wait-and-retry ledger attempt (`providerAttempt`, no own reservation) with `retryOf` = paused attempt.
- `runWithRetryPolicy(policy, provider, request, firstIntent)`: the caller-side loop for tests and hosts: record
  intent -> `dispatch` (permit consumed, one `provider.send`) -> success returns the response and attempt (the
  caller records the receipt) or `onFailure`; repeats only for `RetryNow`. Never sleeps (NFR-001); counts requests.

Interfaces: [contracts/retry-policy.md](contracts/retry-policy.md).

## Technical Context

C++20, MSVC /W4 /WX. Dependencies: MG-340/341 journal, MG-485 ledger link, MG-493 `decideFailover`, MG-177 failure
kinds. Storage: existing tables; one store write transaction per decision plus the journal's own intent
transaction. Threading: the policy is used by the single workspace writer (or a direct store in tests); write
transactions are exclusive, so the "no fork" check and the decision are serialized. Tests: Qt-free
`core.retry_policy_standalone` (memory store; scripted mock provider: 503/500/408/504/timeout/stream cut/429/529/
spend/401/malformed/cancel/dns) and `test_retry_policy_sqlite` (same scenario on a real SQLite file with close and
reopen between steps: attempts, links, numbers, pending decisions and budget totals identical; reopening sends
nothing). Scale: chains <= 10 attempts.

## Constitution Check

- II Qt-free core: retry_policy lives in mg_core, no Qt/network. Pass.
- III no hidden fallback/spend: paused and ambiguous never auto-retried; every retry reserved and recorded first. Pass.
- V test-first: red-phase log before implementation. Pass.
- Studio 2.0: "Uncertain dispatched requests MUST NOT be silently retried" - enforced by the ambiguous class. Pass.
- VI honesty: mocks only; no real provider call. Pass.

Post-design re-check: no violations; no complexity tracking needed.

## Project Structure

```text
include/midigenesis/workspace/retry_policy.h, src/workspace/retry_policy.cpp (mg_core sources list)
tests/core_standalone/retry_policy_scenario.h   shared scenario (open/restart callbacks)
tests/core_standalone/retry_policy_check.cpp    core.retry_policy_standalone (every preset)
tests/workspace_qt/test_retry_policy_sqlite.cpp test_retry_policy_sqlite (real file, reopen)
docs/round3/research/mg-372-retry-policy.md     sources S740-S742
.autonomy/evidence/MG-372/                       red/green logs
```
