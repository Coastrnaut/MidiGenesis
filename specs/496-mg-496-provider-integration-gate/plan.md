# Implementation Plan: MG-496 Provider integration gate

**Branch**: `worktree-agent-a43a21fbeef2d4aa8` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

One Qt test executable, `test_provider_integration_gate` (tests/qt, links mg_qtsupport, mg_workspace_qt, mg_mcp),
drives the real provider factory (MG-482) with scripted adapters installed through its test seam, over a real SQLite
project file that is closed and reopened. No production behaviour changes; the gate is evidence over MG-482..MG-494 and
MG-361. Scenarios:

1. **Offline**: native generation with no provider; transport counters unchanged.
2. **Claude-like request**: `ClaudeConfig` chain (consent gate with a temporary-settings ConsentStore, persistent
   budget, persistent audit, failover policy, retry owner = durable policy), journal intent linked to the ledger
   reservation (MG-494 adoption), receipt stored as a proposal.
3. **Consent revoke**: revoke; next send refused `consent.*` before the adapter; nothing charged; earlier records stay.
4. **Pause and switch**: 429 from the Claude-like adapter -> MG-493 pause; person resolves switch_provider to the local
   profile with consent confirmed; MG-494 `switchProvider` reassigns an orchestration task; the Qwen-like loopback chain
   sends exactly once.
5. **Curated tool loops** (Claude-like and Qwen-like): `mcp::buildRoleClientTools` for `bass_specialist` over the
   song; MG-494 durable tool loop through the chain: offered read + propose run once, proposal on a draft branch, main
   unchanged; unknown tool refused; propose on a locked track refused (no candidate); per-turn bound
   (`maxToolCallsPerTurn`) and loop bound; consent revoked between turns -> next turn refused, no further tool run;
   persistent budget of two requests -> third turn refused before the adapter; one audit row per exchange listing the
   offered tool names; one ledger row per send.
6. **Durability**: canonical fingerprint (events, provider attempts, audit rows, journal entries/attempts, branches and
   heads, proposals, candidates) before close equals the fingerprint after reopen; a read-only reopen writes nothing.
7. **Report**: one JSON line `provider_gate_report: {...}` with network evidence (transport attempts, host lookups,
   network objects: deltas 0), model evidence (exchanges per provider, all mock), refusals by code, durable counts, and
   `real_smoke: "owner_pending"`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Test
**Primary Dependencies**: mg_qtsupport (factory, consent), mg_workspace_qt (SQLite store), mg_mcp (role tools), mg_core
**Storage**: a temporary SQLite workspace file (QTemporaryDir); consent settings in a temporary INI file
**Testing**: the gate itself (`ctest -R test_provider_integration_gate`) plus regression of provider tests
**Constraints**: zero network (transport counters), mocks labelled, no real provider, no user settings touched

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: no core change |
| III Safe integrations | Pass: verifies consent, budget, audit, no fallback, zero network |
| V Test-first | Pass: the gate is the test; red phase recorded before helper fixes |
| VI Honest | Pass: model evidence = mocks; real smoke owner-pending |

## Project Structure

```text
tests/qt/test_provider_integration_gate.cpp
tests/CMakeLists.txt (link mg_workspace_qt, mg_mcp)
docs/round3/research/mg-496-provider-integration-gate.md, docs/research/sources.json, docs/research/source-register.md,
docs/round3/research/research-review.md
```
