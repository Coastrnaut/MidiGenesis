# Implementation Plan: Running work follows a network change (MG-4105)

**Branch**: `fix/mg-4105-running-work-offline` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

- Composer session: the service reads a network key (the window's Models panel settings, `networkSettingsKey`) when a run takes
  its provider from the window's supplier, and `networkSettingsChanged()` cancels a running run whose key differs (the MG-832
  cancel: the request in flight is cancelled, what arrived stays, no resend), with a status prefix. MainWindow wires the key
  source and `ModelManager::providerChanged`. The AI song flow's own provider is not judged here (MG-4071 cancels its chain).
- Claude API verb route: `ApiVerbRoute::retire()` (mg_core, Qt-free) marks the session retired and cancels; `send()` refuses
  `route.api.retired` before anything is sent, also when retired between its first check and the cancel reset. StudioAiConnection
  retires instead of cancelling where MG-4071 drops a session for a network change (networkSettingsChanged, buildVerbApiRoute).

## Technical Context

**Language/Version**: C++20; mg_core (api_verb_route) stays Qt-free; Qt 6 Widgets for mg_gui
**Testing**: core.api_verb_route (retireCase, scripted mock); tests/gui/test_running_work_follows_offline.cpp (real window, holding mock)
**Primary Dependencies**: Qt 6 (QObject signals for providerChanged); the existing MG-832 run cancellation
**Storage**: none new (the network settings are read from the Models panel; nothing is stored by this id)
**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds
**Project Type**: desktop application (studio) plus the Qt-free core library
**Performance Goals**: the run ends within 10 seconds of the change (SC-001)
**Constraints**: built in slot-2b (lead's go, 2026-12-22 ~17:15 EST), targets mg_core_tests and mg_studio_tests only
**Scale/Scope**: 6 source files, 2 tests

## Constitution Check

- Offline default, no silent fallback, no automatic resend: a cancelled request is held, never resent; refusals send nothing. Pass.
- Qt-free core: retire() uses std::mutex only. Pass.
- Mocks never count as real models: both tests use scripted mocks labelled mock. Pass.

Post-design re-check (after Phase 1): unchanged, all pass; no complexity to justify.

## Project Structure

### Documentation (this feature)

```text
specs/4105-mg-4105-running-work-follows-offline/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, contracts/route-retired.md, tasks.md, checklists/
```

### Source Code

```text
include/midigenesis/ai/api_verb_route.h, src/ai/api_verb_route.cpp    retire(), retired(), route.api.retired
src/gui/ai_connection.cpp                                               retire where a session is dropped for a network change
src/gui/composer_session.h/.cpp                                         network key source, networkSettingsChanged()
src/gui/mainwindow.cpp                                                  wiring
tests/ai/budget/api_verb_route_check.cpp                                retireCase
tests/gui/test_running_work_follows_offline.cpp                         3 cases
```

## Complexity Tracking

None.

## Deviation

The code was written right after clarify, before this plan, to keep the read-only window productive; the plan describes that code.
The plan, checklist and tasks were first written directly and then run again through the Skill tool (lead, 2026-12-22).

## Results

Run 2026-12-22 ~17:50 EST in slot-2b on 927704acca (Release, agent-ninja-release; targets mg_core_tests, mg_studio_tests).
Regex `^(core\.api_verb_route|test_running_work_follows_offline|test_verb_api_route_follows_limits|test_composer_session|test_api_verb_route|test_offline_switch_stops_sending)$`:
6 of 6 passed (test_running_work_follows_offline 1.22 s, core.api_verb_route 0.28 s).

Planted faults (scratchpad planted-faults-4105.patch, applied, rebuilt, run, reverted):
- MG_PLANT_4105_RUN_KEPT: test_running_work_follows_offline fails in offlineEndsRun (no "network settings changed" status). Caught.
- MG_PLANT_4105_RETIRE_IGNORED: core.api_verb_route fails (retireCase) and test_verb_api_route_follows_limits fails in
  windowPriceAndCapFollow (the old session sends). Caught.

The build first stopped on C4834 in the new test's destructor (508e37eec4); nothing else failed.
