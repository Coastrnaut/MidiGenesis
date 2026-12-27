# Implementation Plan: Allowance reasons and a request history that keeps recovered and retried answers apart (MG-2449)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Four additions on top of the MG-340 journal, all in mg_core except the SQLite columns and the crash test:

1. `roleAllowance()` (new, read-only, in src/workspace/cost_token_view.cpp beside `costTokenView`, which already builds
   the session and role `CapRow`s with the MG-485 charge rule) returns the role, session and optional journal-limit
   remainders per dimension, the effective allowance and the clamp reason. `ProviderBudgetLedger::reserve`
   (src/workspace/provider_budget.cpp:55-70, `admit()` checks the role budget, then the session budget) appends the
   reason clause to its `ws.budget.exceeded` message when the session budget refuses a role call that its role budget
   admits; `RequestJournal::recordIntent` (request_journal.cpp:448) and the MG-341 retry refusal (:723) name
   `journal_limit` with the numbers. Codes are unchanged.
2. A recovered-receipt route `RequestJournal::recordRecoveredReceipt` (request_journal.cpp, beside `recordReceipt`
   :180-250): the same validation and one transaction as `recordReceipt`, but it accepts only an attempt in state
   `uncertain` with no candidate and no `abandon` resolution, moves it uncertain -> completed (store
   `transitionAttempt`) and the task through the MG-357 system reconcile move (uncertain -> waiting_approval, through
   the existing `driveTask`), and writes `candidate.recovered`. Both routes store `request_journal.receipt_route`.
3. `RequestJournal::requestHistory(task)` (new, read-only): every attempt of the task grouped into retry chains (the
   MG-372 `retry_of` links that `RetryPolicy::chain` follows), with origin labels, MG-341 outcome
   (`classifyOutcome`), charge (`countedMicros`, or the linked ledger row's charge), mock flag (provenance profile id of
   the candidate, or the linked ledger attempt's profile), and the request / response / candidate / edit facts read
   from `journalEntry`, `candidateForAttempt`, `proposal` and `decisions`.
4. The MG-340 crash test (tests/workspace_qt/test_workspace_crash.cpp, `checkRestart` and
   `killAfterSendOffersExplicitRetry`) gains a slot that reads the history after reopen at every kill point.

One new migration adds one nullable column, so older workspaces read as MG-340 (`not_recorded`).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core workspace (`include/midigenesis/workspace/request_journal.h`, `retry_policy.h`,
`provider_budget.h`, `cost_token_view.h`, `store.h`, `src/workspace/schema.cpp`); SQLite store
`src/workspace_qt/sqlite_store.cpp` (request_journal SELECT :774 and INSERT/UPDATE :1249-1256 gain the column); studio
CLI `src/cli/studio/studio_provider.cpp` (rows at :905-940 gain `budget allowance`; `requests history` is a new read
row in the same file)
**Storage**: migration 0012 (the next free number at implement time; 0011_provider_audit_chain.sql is the newest on
main, and MG-2529 also plans a 0012, so whichever lands second takes 0013) adding
`request_journal.receipt_route TEXT CHECK (receipt_route IS NULL OR receipt_route IN ('dispatched','recovered'))`;
pinned SHA-256 in src/workspace/schema.cpp
**Testing**: new program `intent_history_check` (tests/core_standalone/intent_history_check.cpp, MemoryWorkspaceStore,
stand-in sender, no provider) registered in tests/privacy_provider.cmake as `backlog.r8_176.ac01` (allowance and
refusal reasons), `backlog.r8_176.ac02` (recovered vs retry origin), `backlog.r8_176.ac03` (four facts after a
close/reopen of a planted store snapshot); `backlog.r8_176.ac04` runs the new crash-test slot
`historyOrderAfterKill` of `test_workspace_crash` (tests/qt/CMakeLists.txt, same environment as that test, RUN_SERIAL);
CLI test `cli.r8_176_requests_history`; existing `test_workspace_crash`, `test_provider_budget_sqlite`,
`core.provider_budget_standalone`, cost-token-view and MG-341/372 tests unchanged and still passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: history of a task with up to the MG-372 hard maximum of 10 attempts per chain reads in one
snapshot; the decision lookup is bounded (scan of at most 10,000 newest decisions, else `edit` reads `unknown`)
**Constraints**: mg_core stays Qt-free and network-free; no prompt, response, credential, e-mail or path stored or
printed; zero outbound connections in tests; reads write nothing
**Scale/Scope**: about 250 lines in request_journal.cpp and cost_token_view.cpp, one migration, one store column, two
CLI rows, one test program and one crash-test slot

## Constitution Check

- I/II Qt-free, offline core: all logic in mg_core; the SQLite column in mg_workspace_qt. PASS
- III Safe optional integrations: nothing sends, retries, resends or fetches; the recovered route takes bytes the
  caller already holds and is never called by recovery. PASS
- V Proportionate verification: one focused program, one crash-test slot, one CLI test; existing tests as regression. PASS
- VII Privacy: new column is an enum; outputs are ids, codes, digests and numbers. PASS
- Studio 2.0: durable before display; no automatic resend; the person still decides every uncertain request (MG-341). PASS
- Migration rule: a new numbered migration; 0001..0011 untouched with their pinned SHA-256. PASS

Post-design re-check: PASS (no new dependency, no Qt in core, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/2449-mg-2449-extends-mg-340-request-intent-journal-privacy-provider-conse/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/intent-history.md
└── checklists/requirements.md, checklists/intent-history.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/store.h               # JournalEntry.receiptRoute (optional)
include/midigenesis/workspace/request_journal.h     # recordRecoveredReceipt, requestHistory, HistoryRow, AnswerOrigin
include/midigenesis/workspace/cost_token_view.h     # RoleAllowance, roleAllowance()
src/workspace/request_journal.cpp                   # both receipt routes store the route; new functions; journal_limit reason
src/workspace/cost_token_view.cpp                   # roleAllowance from the existing CapRow arithmetic
src/workspace/provider_budget.cpp                   # session-clamp clause in the ws.budget.exceeded message
src/workspace/store.cpp                             # MemoryWorkspaceStore keeps receiptRoute
src/workspace/schema/0012_request_journal_receipt_route.sql, src/workspace/schema.cpp
src/workspace_qt/sqlite_store.cpp                   # read/write the nullable column
src/cli/studio/studio_provider.cpp                  # budget allowance, requests history (read-only rows)
tests/core_standalone/intent_history_check.cpp      # backlog.r8_176.ac01..ac03
tests/workspace_qt/test_workspace_crash.cpp         # historyOrderAfterKill slot (backlog.r8_176.ac04)
tests/cli/studio/requests_history/                  # cli.r8_176_requests_history
tests/privacy_provider.cmake, tests/qt/CMakeLists.txt, tests/cli/CMakeLists.txt,
tests/governance/gate_core_step/core-step-dropped-tests.tsv, tests/r6/end_user_paths/honesty-reasons.json
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for the two CLI rows
```

**Structure Decision**: extend the existing journal, view and CLI files; no new library.

## Splits

- GUI split: show the request history (take history with recovered/retry marks and the four facts) and the clamp
  sentence in the studio window (src/gui/cost_token_panel.* and the studio request panel); needs a new id in the
  studio window slot.
- Out of scope, owned elsewhere: optional raw-transcript encryption (DPAPI transcript features).

## Complexity Tracking

None.
