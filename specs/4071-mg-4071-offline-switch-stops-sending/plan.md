# Implementation Plan: Offline switch stops sending (MG-4071)

**Branch**: `fix/mg-4071-offline-switch` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4071-mg-4071-offline-switch-stops-sending/spec.md`

## Summary

Two protections in the studio connection (src/gui/ai_connection.h/.cpp), as the re-check report G1 asks:
1. The route key of `StudioAiConnection::build()` gains `networkSettingsKey(net)` of the stored network settings (mode, every
   approved host:port, every approved LAN server:port), read from the settings file for every route. A provider kept with
   other network settings is never reused (FR-001), whoever changed the file.
2. A new slot `networkSettingsChanged()` is connected to `ModelManager::providerChanged` in `installStudioAiConnection`. It
   reads the stored key and, only when it differs from the last one seen (FR-004), cancels the kept compose chain, verb chain and
   API verb route session (FR-003) and calls `configurationChanged()`, which drops them (FR-002). The loop
   `configurationChanged() -> reloadProviderSettings() -> providerChanged` ends at the equal key.
3. The API verb route session records the network key it was built with; `verbApiRoute()` hands out no session built with
   another key, and `buildVerbApiRoute()` replaces such a session (FR-005).
`contextReply` (MG-4048, lines 405-434) is not touched.

## Technical Context

**Language/Version**: C++20, MSVC, Qt 6 Widgets (studio only; mg_core untouched)
**Primary Dependencies**: existing qt::NetworkSettings, qt::loadNetworkSettings, ModelProvider::cancel, ApiVerbRoute::cancel
**Storage**: the window's settings file (read only)
**Testing**: QtTest offscreen, `tests/gui/test_offline_switch_stops_sending.cpp` in mg_studio_tests (glob), planted loopback server
`tests/support/mock_http_server.h`, in-memory credential store with no key
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: desktop studio
**Performance Goals**: one settings-file read per route (already done when a chain is built)
**Constraints**: no outbound connection in tests; the LAN server and host are never contacted
**Scale/Scope**: two source files and one test

## Constitution Check

- I Native toolchains: C++/CMake/Qt, no new tool. Pass.
- II Local-first, offline core: mg_core unchanged; the fix makes the person's Offline choice hold. Pass.
- III Safe optional integrations: no silent fallback or switch; a cancelled request is never resent (MG-585). Pass.
- V Proportionate verification: one offscreen test with planted faults; failing log before the fix kept. Pass.
- VI Honest claims: places not fixed are named, not claimed. Pass.
- VII Privacy: no key, no outbound connection, nothing logged. Pass.

## Project Structure

```text
src/gui/ai_connection.h      networkSettingsKey(); slot networkSettingsChanged(); netKey_, verbApiNetKey_
src/gui/ai_connection.cpp    build() key; networkSettingsChanged(); install connects providerChanged; verb route key check
tests/gui/test_offline_switch_stops_sending.cpp   five cases
tests/governance/gate_core_step/core-step-dropped-tests.tsv   row for the new test (dropped by the core filter: GUI)
```

**Structure Decision**: no new module; the fix stays in the connection that keeps the providers.

## Results

Batch P, integration tree `integ/w1-batch-p` (gated as fb5dd0b012); full logs in C:/GIT/MidiGenesis-tmp/batch-p-logs/.

- Build: the test first did not compile (afb9d59ff3: QPushButton include, a step-name check removed); then mg_studio_tests
  built with rc 0.
- Before the fix (T003, SC-006): C:/GIT/MidiGenesis-tmp/spec6-logs/mg4071/before-fix.log, built in slot-2b (the log does not name its commit; its line numbers fit the tests of 0f7880fedb, which has the fix, so the fix was taken back in place: reader EE item 9): offlineFromModelsPanel, offlineWrittenElsewhere,
  runningRequestCancelled and hostAndLanServerRemoved fail ("a new connection after Offline"), routeKeyHasNetwork passes.
- After the fix (T009, C:/GIT/MidiGenesis-tmp/batch-p-logs/after-4071.log): test_offline_switch_stops_sending and its neighbours test_ai_connection_e2e,
  test_declined_consent_offline, test_declined_offer_reopen, test_provider_panel and backlog.r8_301.ac01/ac02/ac03: 8 of 8 passed.
- Planted faults in the product (all-plants.patch; plant-k4071a.log, plant-k4071b.log): `MG_PLANT_4071_KEY_WITHOUT_NETWORK`
  (the network part left out of the route key) fails offlineWrittenElsewhere (a new connection after Offline: 2 -> 3);
  `MG_PLANT_4071_KEY_MODE_ONLY` (only the mode in the key) fails hostAndLanServerRemoved and routeKeyHasNetwork. Control
  with no variable: Passed. The plants were taken back and `git diff` was empty before the final tip.
- Registration (FR-006): the places with the same fault that this feature does not fix are those marked in the spec's
  inventory and Assumptions: the Claude Code route (fixed since by MG-4104), a composer session run already going, an open Proof E run and the verb route's cap and price copies; no new id was allocated here.
