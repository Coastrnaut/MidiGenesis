# Implementation Plan: Running studio work follows Offline (MG-4227)

**Branch**: layer 1 on `fix/mg-4105-running-work-offline`; layer 2 on `fix/mg-4227-layer2`, continued on
`fix/mg-4227-layer2-reader` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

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
  panels.cpp. MG-4227 is recorded only when both layers are gated.
- Layer 2, running calls (US4, FR-008, FR-010): one small class, `OfflineWatch` (offline_watch.h), asks the Offline check about every
  250 ms on its own thread while a Claude Code program runs and ends that program once. The factory send, the single send and the
  usage reading use the same check; the HTTP transport has its own watch inside its wait (`LiveNetworkWatch`, llm.cpp). The adapter
  tells the two stops apart: `cancel()` is the person's, `stopForOffline()` is Offline's. After an Offline stop everything the
  program had written is still read, so a complete answer is the result; only a call cancelled without one is reported stopped.
- Layer 2, factory rules (US3, FR-006): the runner asks the route before each song whether it holds back (`Route::sendHold`), so
  a batch pauses with net.offline before it takes the next song. A song stopped after its program had started is classed
  `offline_stopped`, state `uncertain`; one refused before the start is `offline`, state `refused`, and stays to be made.
- Layer 2, small gaps: the transport judges the settings once more after the name lookup (FR-005); the two critique commands hand
  the studio's stored Offline to their one request (FR-011); governance.connection_sites reads each request and chain variable and
  the value it is given (FR-009).

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets (mg_gui), Qt Core/Network (mg_qt); in mg_core only the factory runner's rules (no Qt)
**Testing**: tests/gui/test_running_work_follows_offline.cpp (handed-in holding mock), tests/gui/test_offline_stops_claude_code.cpp
(studio factory route, stand-in program with FAKE_CLAUDE_COUNT), layer 2 in tests/gui/test_studio_chain_live_network.cpp,
tests/gui/test_factory_ask.cpp, tests/qt/test_claude_cli_usage_reader.cpp, tests/core_standalone/factory_run_check.cpp and the two
critique host checks in tests/cli/studio/critique
**Primary Dependencies**: MG-4105 (network key, cancel), MG-4104 (offlineRefusal, offlineCheck), MG-2335 (liveNetwork, layer 2)
**Storage**: none new; the usage log's existing field `possible_send` is also written for a reading that Offline stopped
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds
**Project Type**: desktop application (studio)
**Performance Goals**: a run ends within 10 seconds of Offline (SC-001)
**Constraints**: slot-2b build of the needed targets only; no change to src/qt/llm.cpp address handling (MG-3906); the command
line's Claude Code factory runs unchanged (Music's lanes: their route has no Offline check, so it never holds back)
**Scale/Scope**: layer 1: 6 source files, 2 tests; layer 2: about 20 source files, 8 test files

## Constitution Check

- Offline default, no silent fallback, no automatic resend: a stopped or refused request is never resent; refusals start nothing. Pass.
- Qt-free core: the change in src/ai/factory uses no Qt. Pass.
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
include/midigenesis/qt/offline_watch.h                                     the watch while a Claude Code program runs
include/midigenesis/qt/claude_cli.h, src/qt/claude_cli_provider.cpp        stopForOffline, the kept complete answer
include/midigenesis/qt/cli_studio_route.h, src/qt/cli_studio_route.cpp     single send and usage reading
include/midigenesis/ai/factory.h, src/ai/factory/factory_run.cpp, factory_cells.cpp   sendHold, the two Offline classes, the pause
src/gui/cli_send_preview.cpp                                               "may be charged" after a stopped single send
src/qt/llm.cpp                                                             the look after the name lookup
src/qt/netpolicy.cpp, src/cli_ws/studio_host.cpp, src/cli/studio/studio_core.cpp   critique follows the stored Offline
tests/governance/connection_sites.cmake, connection-sites.txt              every request and chain
tests/gui/test_running_work_follows_offline.cpp, tests/gui/test_offline_stops_claude_code.cpp,
tests/gui/test_studio_chain_live_network.cpp (layer 2)
```

## Complexity Tracking

None.
