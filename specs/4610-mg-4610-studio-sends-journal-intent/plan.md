# Implementation Plan: Studio sends journal their intent

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

## Summary

When a studio send names a session task, the persistent budget layer records a linked request intent (journal entry plus provider-ledger
reservation, one save), marks it dispatched in the journal, then forwards. The answer path records a receipt or a failure. Verb sends
stay as today and the guide says so.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `PersistentBudgetProvider::send/forward` (src/workspace/provider_budget.cpp:847-920); `recordLinkedIntent`
(:922-935); `RequestJournal::recordIntent/beginDispatch/recordReceipt/recordFailure/recover`
(include/midigenesis/workspace/request_journal.h:182-215); the studio chain options (src/gui/mainwindow.cpp:258-263,
`ProviderChainOptions::PersistentBudget`); studio reopen recovery (src/gui/document.cpp:1617-1634)

**Storage**: existing journal and provider-ledger tables; no migration

**Testing**: QtTest with the scripted stand-in provider; a kill-after-send case run as a child process (as the MG-833 recovery tests do)

**Target Platform**: all three

**Constraints**: core stays Qt-free (src/workspace); no resend after recovery (MG-341); no answer text in failures (MG-340)

**Scale/Scope**: 3-5 hours; FR-004 may split to a second id (cycle-time rule 7)

## Design (read at the copy's commit)

- **Binding**: `PersistentBudget` options gain an optional journal binding: the store opener, the task id and the request digest
  function. A studio path that sends for a task sets it; verb sends leave it empty.
- **Send**: with a binding, the layer calls `recordLinkedIntent` (reserve + intent, one save) instead of `port_.reserve`, then
  `journal.beginDispatch` and `port_.markDispatched`; on any failure before sending it releases and returns a "nothing was sent" failure
  with `ws.journal.persistence` when the save failed.
- **Answer**: the task path that saves a candidate records `recordReceipt`; failures record `recordFailure(code, usage)`.
- **Recovery**: unchanged code: `recoverSession` and the MG-833 ledger recovery already mark leftovers uncertain; the test proves the
  intent is listed with its task.
- **Guide**: docs/guides/ai-composer.md "What is saved and when": add the verb-send sentence (FR-006).

## Constitution Check

- Durable before send, no automatic resend (Round 3 rules): strengthened. Pass.
- Mocks never count as real models: scripted stand-in only. Pass.
- Qt-free core: the layer change is in src/workspace. Pass.

## Project Structure

```text
include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp   # journal binding
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp             # pass the binding
src/gui/<task send paths found in T001>                                             # set the binding; record receipt/failure
tests/workspace_qt/<journal intent test>.cpp                                         # FR-007
docs/guides/ai-composer.md                                                           # verb-send sentence
```

## Complexity Tracking

| Risk | Why | Mitigation |
|---|---|---|
| Size over 3 h | three layers | split FR-004 into its own id if T001 finds more than two task send paths |
