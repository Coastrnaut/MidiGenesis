# Implementation Plan: MG-493 Provider failover policy

**Branch**: `worktree-agent-afb2dbbf6867cc385` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core decision rule (`include/midigenesis/ai/failover_policy.h`, mg_core ai): `decideFailover(failure,
keyFileAccountActive)` -> `KeyFailover` (401/403 with key-file accounts: the existing AccountFailoverProvider already
does it), `Pause` (rate_limited, spend_limit, overloaded: never automatic, no account switch, no remote fallback;
choices wait-and-retry, continue-offline, switch-provider, cancel) or `Fail`. Workspace pause log
(`include/midigenesis/workspace/provider_pause.h`, mg_core ws): pauses and resolutions stored as events
(`provider.paused`, `provider.pause_resolved`, subject = the MG-485 attempt id) through the store port; `pending()`
after restart; `resolve()` requires a user actor, one resolution per pause, a different profile plus a consent
confirmation for switch-provider, and for wait-and-retry reserves a new MG-485 attempt (refused when the budget is
exhausted, pause stays). `FailoverPolicyProvider` decorator marks paused failures not retryable, appends the pause
explanation and records the pause through a port. Factory: optional `failoverPolicy` binding; layer
`failover_policy` sits between `budget` and `persistent_budget`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core ai provider failures, keyfile AccountFailoverProvider (unchanged), ws events/store port, MG-485 ledger; mg_qtsupport factory
**Storage**: existing `events` table (no migration)
**Testing**: `core.failover_policy_standalone` (decision table for every failure kind, decorator, pause log with memory store: pending, resolution rules, accounting); `test_provider_factory` (429/529/spend through the full chain: one adapter call, no account switch with two fake key-file accounts, pause recorded; 401 key-file switch unchanged); `test_provider_budget_sqlite` gains a restart case for pending pauses
**Constraints**: nothing sends on its own; Qt-free core

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass |
| III Safe integrations | Pass: no automatic retry/fallback/account switch |
| V Test-first | Pass |
| VI Honest | Pass: mock providers only; provider facts from S400/S531 |
| Studio 2.0 human control | Pass: only a user resolves; consent re-checked for a new provider |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/failover_policy.h, src/ai/failover_policy.cpp
include/midigenesis/workspace/provider_pause.h, src/workspace/provider_pause.cpp
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp
tests/core_standalone/failover_policy_check.cpp, tests/qt/test_provider_factory.cpp,
tests/workspace_qt/test_provider_budget_sqlite.cpp, tests/CMakeLists.txt
docs/round3/research/mg-493-provider-failover-policy.md, docs/guides/provider-operations.md
```
