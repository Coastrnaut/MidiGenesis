# Implementation Plan: MG-566 Provider consent and privacy race

**Branch**: `worktree-agent-aa2e56c0cdd6ee34e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A consent race test in tests/qt (globbed, linked additionally with mg_workspace_qt): the provider factory builds a local
OpenAI-compatible chain (`LoopbackConsent::Require`, network LocalOnly) with a `ConsentStore` (settings file in a temp
folder, never the user's) and a `ConsentRequest`; the endpoint is `tests/support/mock_http_server.h` on 127.0.0.1. Each
request is journaled (`RequestJournal::recordIntent`, `dispatch` consuming the permit, then `recordReceipt` or
`recordFailure`) on a real SQLite song file with a session and a task. Sequence: completed (stored receipt) -> running
(server `silent`; a QTimer on the same thread revokes when the server has 2 requests) -> 2 queued (refused) -> branch
switch (`createBranch` + `DocumentBridge` edit on the alternative) -> restart (close, reopen, reload the consent store
from the same file, `scanRecovery`) -> new chain refused -> new explicit session grant -> exactly one more request.
Oracles: server request count, `transportCounters().attempts`, journal `availableProposals`. Privacy slot: body equals
`previewPayload(req).body`, redaction report counts, no secret/path/e-mail substrings, two messages. No product change
expected; any violation is repaired test-first.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core/Network/Sql
**Primary Dependencies**: ProviderFactory, ConsentStore/ConsentGatedProvider, OpenAI-compatible adapter, guarded
transport and counters, RequestJournal, WorkspaceService, startup recovery, MockHttpServer
**Testing**: `test_fault_consent_race` (QtTest, RUN_SERIAL)
**Constraints**: loopback only; no real provider; single thread (the transport's own event loop); no window

## Constitution Check

| Principle | Status |
|---|---|
| III Optional integrations, consent, no hidden fallback | Pass (verified) |
| V Test-first | Pass |
| VI Mocks never reported as real models | Pass (scripted loopback server, labelled) |
| VII No secrets in logs/payloads | Pass (redaction verified) |

## Project Structure

```text
tests/qt/test_fault_consent_race.cpp     (globbed by tests/CMakeLists.txt)
tests/fault_storage.cmake                (extra link + RUN_SERIAL)
docs/round3/research/mg-566-provider-consent-and-privacy-race.md
```
