# Implementation Plan: MG-494 Resume/retry routing

**Branch**: `worktree-agent-a43a21fbeef2d4aa8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Four parts, all through existing durable authorities (no new tables, no migration):

1. **Durable tool loop** (`include/midigenesis/workspace/durable_tool_loop.h`, mg_core ws). The MG-174 loop gains an
   optional journal hook interface (`ai::ToolLoopJournal`, `ToolLoopOptions::journal`); without it behaviour is
   byte-for-byte unchanged. `ws::DurableToolLoop` implements the hooks on the workspace store: write-ahead
   `toolloop.turn_dispatched` before every provider send, `toolloop.turn_answered` / `toolloop.turn_failed` with the
   answer stored as a content blob before any tool of that turn runs, `toolloop.tool_started` /
   `toolloop.tool_result` around every handler, `toolloop.finished`. On resume the hooks replay saved answers and tool
   results (zero calls), substitute an is_error result for a started-but-unsaved tool that is not safe to repeat,
   refuse to send a turn whose dispatch is recorded without an answer (`toolloop.decision_needed`) until a person
   resolves it (`resolveUnknownTurn`: retry with acknowledgement, or abandon). A re-sent turn is marked
   `resent_after_unknown` (model nondeterminism). `loopStatus` is read-only.
2. **Linked reservation (gap a)**. `ws::PersistentBudgetProvider::adoptReservation(id)` makes the next send use an
   attempt reserved beforehand (checked: reserved state, same role and profile) instead of reserving again;
   `reservationFor(req)` computes the same worst case the layer would reserve. `ws::recordLinkedIntent(journal, port,
   reservation, intent)` reserves the ledger attempt, then records the journal intent linked to it
   (`IntentInput::providerAttempt`, no own reservation); a refused intent releases the reservation at no charge.
   `qt::ProviderChain::adoptReservation` / `reservationFor` forward to the layer. MG-372 `runWithRetryPolicy` gains
   `RetryRunOptions::ledger` so every attempt of a chain (first and automatic retries) is a linked reservation adopted
   by the chain: one charge per attempt in both views.
3. **Retry owner (gap b)**. `ProviderChainOptions::retryOwner` (`Pipeline` default = today, `DurablePolicy`). With
   `DurablePolicy` the MG-176 budget layer gets zero automatic retries and an empty MG-177 retry policy; a build whose
   `budget.maxRateLimitRetries > 0` is refused with `factory.retry_owner`. `ChainRecord::retryOwner` reports it.
4. **Resume routing** (`include/midigenesis/orchestration/resume_routing.h`, mg_core orch). `resumeOverview(store)`:
   read-only list of MG-341 pending decisions, MG-493 pending pauses and interrupted durable tool loops with their
   choices. `ResumeRouter::switchProvider` (person only, different valid profile, consent confirmation for a
   non-offline target, refused while the task has an unresolved unknown request or loop turn) delegates to the MG-360
   `AssignmentService::reassign`. `ProviderBudgetLedger::renewSession` (person only) opens a new session budget period
   (new label, explicit limits, role budgets copied with their limits) and records `budget.renewed`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX (VS 2022 CI: compile-time constants via static_assert)
**Primary Dependencies**: mg_core ai (toolloop, provider), ws (store port, request journal, MG-485 ledger, MG-372 retry
policy, MG-493 pauses), orch (MG-360 assignment); mg_qtsupport factory
**Storage**: existing `events`, `blobs` (kind response), `provider_attempts`, `request_journal`; no migration
**Testing**: `core.resume_routing_standalone` (Qt-free: crash-point matrix for the durable tool loop on the memory
store, linked intents, retry-chain linking, renewal, switch, overview); `test_resume_routing_sqlite` (workspace_qt:
interrupted loop and linked intents survive close/reopen of a real SQLite file); `test_provider_factory` (retry owner,
adoption through a full chain, journal/ledger/accounted totals equal)
**Constraints**: nothing sends on its own; core Qt/network-free; records hold ids, codes, digests and fixed text; turn
content only as local blobs
**Scale**: loops <= 32 turns, <= 8 tool calls per turn (MG-174 bounds)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: all new logic in mg_core; factory changes in mg_qtsupport only |
| III Safe integrations | Pass: no automatic send on resume; explicit acknowledged retries; no fallback |
| V Test-first | Pass: red log before implementation |
| VI Honest | Pass: mocks labelled; nondeterminism acknowledged; no real provider |
| Studio 2.0 human control | Pass: person-only resolution, switch, renewal |

Post-design re-check: pass.

## Thread and transaction boundaries

- Every durable loop record is one store write transaction (event + optional blob) committed before the loop proceeds;
  the provider send happens outside any transaction. The loop runs on the caller's thread.
- `recordLinkedIntent`: ledger reservation (one transaction, through the port), then journal intent (one
  transaction). Crash in between leaves a reserved ledger attempt that MG-485 recovery charges conservatively
  (uncertain) - documented; never under-charged.
- Chain adoption state is per chain, single-use, cleared on every send.

## Project Structure

```text
include/midigenesis/ai/toolloop.h, src/ai/toolloop.cpp                    (journal hooks)
include/midigenesis/workspace/durable_tool_loop.h, src/workspace/durable_tool_loop.cpp
include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp   (adopt, reservationFor, renewSession, recordLinkedIntent)
include/midigenesis/workspace/retry_policy.h, src/workspace/retry_policy.cpp          (RetryRunOptions::ledger)
include/midigenesis/orchestration/resume_routing.h, src/orchestration/resume_routing.cpp
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp               (retryOwner, adoptReservation)
tests/core_standalone/resume_routing_check.cpp, tests/workspace_qt/test_resume_routing_sqlite.cpp,
tests/qt/test_provider_factory.cpp, tests/CMakeLists.txt, CMakeLists (sources)
docs/round3/research/mg-494-resume-retry-routing.md, docs/research/sources.json, docs/research/source-register.md
```
