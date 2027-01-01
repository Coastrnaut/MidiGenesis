# Implementation Plan: What a person sets for the AI roles holds in the run

**Branch**: `feat/mg-1313-role-settings-hold` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1313-mg-1313-privacy-provider-spend-ledger-musician-interact/spec.md`

## Summary

A run takes the saved settings of the roles at its start, gives no AI to a role that is set to offline or to another AI, and applies the saved limits. It names each role that stays offline and why.

## Technical Context

**Language/Version**: C++20, Qt 6 for the two windows

**Primary Dependencies**: none new

**Storage**: the resume record of a run gets one optional field; the session record's list of offline roles (MG-4735) is used as it is; the song store is unchanged

**Testing**: CTest; core check with a recording stand-in, window tests offscreen

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: core library and desktop studio

**Performance Goals**: none

**Constraints**: without settings and changes every request byte for byte as today; no text for an AI and no consent text changes

**Scale/Scope**: 7 source files, 4 test files, 1 page

## Constitution Check

- I, II: the rule sits in the Qt-free core, nothing new to install. Pass.
- III: fewer requests than today, never more; no switch to another AI; the saved choice "offline" holds. Pass.
- IV: proposals and approvals unchanged. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: the status says what ran offline and why; old records stay readable. Pass.

After the design: no change, no violation.

## Design

- **Core rule**: `SessionConfig::roleLimits`, a map from role to `RoleRunLimit {offline, reason, maxRequests, maxOutputTokens}`. `runLimitsFor(stored, connection)` in `role_configuration.cpp` builds it from the stored settings and the
  profile id of the run's connection, and uses `roleProviderBudget`. An empty map is the behaviour of before. `addHandedOffline` adds the roles handed over in this session.
- **Use**: `Coordinator::contextFor` returns no provider for an offline role and takes the lowest of the limits; `attachTools` caps the calls of a loop with the role's number (1 left: a single request without tools, as when too few calls are
  left); `fairCallShare` doesn't count offline roles. The parallel analysis batch is offline already.
- **Settings read once**: `ComposerSessionService::readRoleSettings`, before the consent question. An error stops a run with the AI.
- **Same AI?** `ProviderAccess::profile` and `AiSongFlow::Connection::profile` carry the profile id (kind, address and model). An unknown one counts as another AI.
- **Told**: `roleNotice()` is part of the status when the run starts and resumes, and of the message of "Compose with AI steps". `offlineRoles()` starts with the roles that are offline by setting, so the end of the run and the reopened song
  name them through MG-4735's list.
- **Resume**: `role_limits` in the resume record; absent means an empty map. `stricterLimits` joins it with the settings of now. A resumed run plays its stored answers through the same counters before it sends anything, so requests sent before
  the stop count. MG-4765 refuses a resume whose AI is gone; that doesn't apply when every role is offline by setting.
- **Role settings**: one line when nothing is saved; 4 requests are offered when an AI is chosen for a role with 0.

## Joining

1. The branch starts from the line that holds MG-4735 and MG-4749 (check/g7-d at 59279c8bda), because all three change `ComposerSessionService::start` and the resume record.
2. MG-1374 joins after it. Its mark in `ProviderBudget`, set by `roleProviderBudget`, has to become a field of `RoleRunLimit`, set in `runLimitsFor`, kept by `stricterLimits` and the resume record, and set in `contextFor`. Git shows no conflict
   for this; the test with 4,096 saved, 1,024 as first value and 8,192 as the connection's limit does.
3. MG-4589 joins last, with the owner's yes. It adds the total of the run to the same record.

## Sentences

New in this feature, for the owner: "Offline by the saved settings: %1."; the four reasons in data-model.md; "Not started: the saved settings of the roles can't be read (%1), so the program can't tell which roles are set to offline. Nothing was
sent. The run can start without the AI."; "Offline: every role of this run is offline by its saved settings; nothing is sent."; "%1: nothing is saved for this role. It follows the run."; "A new run takes these settings."; the paragraph in the
guide.

Built on 2026-12-31 in research's words, for the owner to read (FR-009): "saved for MODEL; this run uses OTHER. Choose the AI again in Role settings to use it."

## Project Structure

### Documentation (this feature)

```text
specs/1313-mg-1313-privacy-provider-spend-ledger-musician-interact/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/consent-and-limits.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/{coordinator,role_configuration}.h
src/orchestration/coordinator.cpp, src/orchestration/roles/role_configuration.cpp
src/gui/{composer_session,ai_song_flow,ai_connection,role_config_panel,mainwindow}.cpp and headers
tests/orchestration/role_run_limits_check.cpp (new), registered in tests/ai_song_flow.cmake; tests/support/role_recorder.h (new)
tests/gui/{test_role_tool_option,test_role_config_panel,test_ai_song_flow_roles}.cpp
docs/guides/ai-composer.md
```

**Structure Decision**: no new product file.

## Complexity Tracking

None.
