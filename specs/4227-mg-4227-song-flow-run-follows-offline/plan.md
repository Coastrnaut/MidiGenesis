# Implementation Plan: Running studio work follows Offline (MG-4227)

**Branch**: layer 1 on `fix/mg-4105-running-work-offline`; layer 2 on `fix/mg-4227-live-network` (cut from
`feat/r7-g010-privacy`) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

- Layer 1a (US1): `ComposerSessionService::chooseProvider` notes the network key on the handed-in branch too (today only the
  window's supplier branch does), so `networkSettingsChanged()` ends such a run with MG-4105's cancel. A second source,
  `setOfflineSource`, wired in MainWindow from the Models panel's stored mode, lets the status say "Offline stopped the run; the
  results that arrived are kept." Planted fault `MG_PLANT_4227_OVERRIDE_OPEN` leaves the handed-in branch out;
  `MG_PLANT_4227_BEFORE_FIX` undoes layer 1 for the red run. Both live only in the slot's uncommitted planted patch.
- Layer 1b (US3): `FactoryCliRouteFacts` gains an optional offline check; `CliSender::send` refuses `net.offline` (policy refused)
  before building the chain, so no program starts. The two studio resolvers (studio_shell.cpp Run page, factory_ask_view.cpp Ask
  view) pass the studio route's `offlineCheck()`; the command line (factory_host) passes none and is unchanged.
- Layer 2 (US2): the studio chain builds set `ProviderChainOptions::liveNetwork` (MG-2335) to a source that reads the stored
  network settings: ai_connection.cpp route(), mainwindow.cpp (composer supplier and the two other chains), provider_studio.cpp,
  panels.cpp. Built after slot 1's branch; MG-4227 is recorded only when both layers are gated.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (mg_gui), Qt Core/Network (mg_qt); mg_core untouched
**Testing**: tests/gui/test_running_work_follows_offline.cpp (handed-in holding mock), tests/gui/test_offline_stops_claude_code.cpp
(studio factory route, stand-in program with FAKE_CLAUDE_COUNT), layer 2 in tests/gui/test_studio_chain_live_network.cpp
**Primary Dependencies**: MG-4105 (network key, cancel), MG-4104 (offlineRefusal, offlineCheck), MG-2335 (liveNetwork, layer 2)
**Storage**: none new
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds
**Project Type**: desktop application (studio)
**Performance Goals**: a run ends within 10 seconds of Offline (SC-001)
**Constraints**: slot-2b build of the needed targets only; no change to src/qt/llm.cpp address handling (MG-3906); the command
line's factory runs unchanged (Music's lanes)
**Scale/Scope**: layer 1: 6 source files, 2 tests; layer 2: 5 source files, 1 test

## Constitution Check

- Offline default, no silent fallback, no automatic resend: a stopped or refused request is never resent; refusals start nothing. Pass.
- Qt-free core: no mg_core change. Pass.
- Mocks never count as real models: scripted mocks and the stand-in program only, labelled. Pass.
- Zero outbound connections in tests: no network; an invented key built at run time only. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/4227-mg-4227-song-flow-run-follows-offline/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, contracts/offline-stops-running-work.md, tasks.md, checklists/
```

### Source Code

```text
src/gui/composer_session.h/.cpp        handed-in branch notes the key; setOfflineSource; Offline status wording
src/gui/mainwindow.cpp                 offline source wiring (layer 1); liveNetwork at three chain builds (layer 2)
include/midigenesis/qt/factory_cli_route.h, src/qt/factory_cli_route.cpp   FactoryCliRouteFacts::offline, refusal in send
src/gui/studio_shell.cpp, src/gui/factory_ask_view.cpp                     pass the studio route's offline check
src/gui/ai_connection.cpp, src/gui/provider_studio.cpp, src/gui/panels.cpp liveNetwork (layer 2)
tests/gui/test_running_work_follows_offline.cpp, tests/gui/test_offline_stops_claude_code.cpp,
tests/gui/test_studio_chain_live_network.cpp (layer 2)
```

## Complexity Tracking

None.
