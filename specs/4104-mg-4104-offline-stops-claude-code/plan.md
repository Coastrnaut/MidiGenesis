# Implementation Plan: Offline stops Claude Code (MG-4104)

**Branch**: `fix/mg-4104-offline-claude-code` (on top of MG-4071) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One small function, `qt::offlineRefusal(check)` (src/qt/cli_studio_route.cpp), returns the `net.offline` refusal while the
route's offline check answers true. It is called where a send begins: `CliStudioRoute::prepare()` (before the preview, which
covers compose and the verbs: their only path is `CliRouteVerbTransport::send` -> `prepare`), `CliStudioRoute::send()` (a preview
made earlier), the factory view's arm and resolver (src/gui/factory_ask_view.cpp) and the studio shell's factory resolver
(src/gui/studio_shell.cpp). `AiConnectionWiring::cliRoute()` sets the check: true when the window's settings file stores
`network/mode` and it loads as Offline. `installStudioAiConnection` connects `ModelManager::providerChanged` to end a running
send (`CliStudioRoute::cancel()`) when the route's check answers true. The route's usage-reader code (a6d635a3fb on
feat/usage-reader-shared) is not touched.

## Technical Context

**Design (moved from spec FR-007)**: the check is one small function, called where a send begins (prepare, Send, the factory arm
and resolvers); the usage-reader code of the route is not touched.

**Language/Version**: C++20, MSVC, Qt 6 (mg_qt, mg_gui); mg_core untouched
**Testing**: tests/gui/test_offline_stops_claude_code.cpp (mg_studio_tests, offscreen), stand-in `fake_claude_cli` only
(MG_FAKE_CLAUDE definitions added for it in tests/qt/CMakeLists.txt)
**Constraints**: no real claude program, no key, no network
**Scale/Scope**: six source files, one test

## Constitution Check

- II Offline: the person's Offline choice now holds for the Claude Code route. Pass.
- III No silent fallback or switch, no resend: a refusal is final; a cancelled send is never resent. Pass.
- V/VI: planted fault; places not covered (running factory batch, Local only) named. Pass.
- VII: no credentials read; the stand-in only. Pass.

## Project Structure

```text
include/midigenesis/qt/cli_studio_route.h  setOfflineCheck, offlineCheck, offlineChosen, offlineRefusal
src/qt/cli_studio_route.cpp                offlineRefusal; calls in prepare() and send()
src/gui/ai_connection_wiring.cpp           the check from the settings file
src/gui/factory_ask_view.cpp, src/gui/studio_shell.cpp   factory arm and resolvers
src/gui/ai_connection.cpp                  providerChanged -> cancel a running send
tests/gui/test_offline_stops_claude_code.cpp, tests/qt/CMakeLists.txt
```

## Results

Batch P, integration tree `integ/w1-batch-p` (gated as fb5dd0b012); full logs in C:/GIT/MidiGenesis-tmp/batch-p-logs/.

- Merge (T008): MG-4071 at 36f24c043f went into this branch as 12db431557, and its compile fix afb9d59ff3 as 618ade09a4; both
  hooks stay in `installStudioAiConnection` (src/gui/ai_connection.cpp:871-880: the MG-4104 cancel and the MG-4071
  networkSettingsChanged connection).
- Build: the test first did not compile in batch P (C2661: inside the QObject test class a helper named `connect` is hidden
  by QObject::connect); renamed `connectRoute` (1ff7608036). mg_studio_tests then built with rc 0.
- Clean run (T009, evidence/after.log): test_offline_stops_claude_code, test_cli_send_preview, test_factory_ask,
  test_proof_d_cases and test_offline_switch_stops_sending passed, 5 of 5 (with the MG-4071 neighbours: 9 of 9).
- Planted faults in the product (all-plants.patch, each with its own variable; plant-k4104a.log, plant-k4104b.log):
  `MG_PLANT_4104_MODE_NOT_READ` (the offline check always false) fails refusesBeforePreview, runningProgramEnded,
  noStoredModeOldRoute and plantedModeNotRead; `MG_PLANT_4104_SHOWN_OFFLINE_NOT_STORED` (no `activated` connection) fails
  noStoredModeOldRoute. Control with no variable: Passed. The plants were taken back and `git diff` was empty before the
  final tip.

## Notes moved from spec.md (reader ae11, 2026-12-23)

- Order deviation: the code and test were committed (d0405f8a6c) before the spec, to use a running build window.
- MG-4104 sits on top of MG-4071 on the same branch history; MG-4071's tip does not contain it.
- The one check (`offlineRefusal`, src/qt/cli_studio_route.cpp) is asked at prepare, Send, the factory arm and both route
  resolvers (FR-003, FR-007).
