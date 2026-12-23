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

(filled after the build and test run)
