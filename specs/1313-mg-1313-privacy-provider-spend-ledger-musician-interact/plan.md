# Implementation Plan: What a person sets for the AI roles holds in the run

**Branch**: builder's own | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1313-mg-1313-privacy-provider-spend-ledger-musician-interact/spec.md`

## Summary

A run takes the saved settings of the roles at its start, gives no AI to a role that is set to offline or to another AI, applies the saved limits, and lets a person set the total. It names each role that stays offline and why.

## Technical Context

**Language/Version**: C++20, Qt 6 for the two windows

**Primary Dependencies**: none new

**Storage**: the resume record of a run gets two optional fields; the song store is unchanged

**Testing**: CTest; core check with a recording stand-in, window tests offscreen

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: core library and desktop studio

**Performance Goals**: none

**Constraints**: without settings and changes every request byte for byte as today; no text for an AI and no consent text changes

**Scale/Scope**: 7 source files, 3 test files, 2 pages

## Constitution Check

- I, II: the rule sits in the Qt-free core, nothing new to install. Pass.
- III: fewer requests than today, never more; no switch to another AI; the saved choice "offline" holds. Pass.
- IV: proposals and approvals unchanged. Pass.
- V: each requirement has a test with a planted fault. Pass.
- VI, VII: the status says what ran offline and why; old records stay readable. Pass.

After the design: no change, no violation.

## Design

- **Core rule**: `SessionConfig` gets `roleLimits`, a map from role to `{bool offline; std::string reason; ProviderBudget-like maxRequests, maxOutputTokens}`. `runLimitsFor(stored, connection)` in
  `role_configuration.cpp` builds it from the stored settings and the connection of the run, and uses `roleProviderBudget`. An empty map is today's behaviour.
- **Use**: `Coordinator::contextFor` returns no provider for an offline role and takes the lowest of the limits; `attachTools` caps the calls of a loop with the role's number (1 left: a single request without tools, as
  today when too few calls are left); `fairCallShare` doesn't count offline roles. The analysis batch is offline already.
- **Told**: before the start the plan line and the message of "Compose with AI steps" list the offline roles with their reasons. `Coordinator` keeps the list of roles that found the run limit used up (not only the first,
  as the log line does) and both windows add it to the final status.
- **Settings read once**: `MainWindow` hands the panel a function that returns the stored settings or an error, beside today's list of roles without tools. An error stops a run with the AI.
- **Run limit**: `StartParams.outputTokens` (8,192), a field in both windows, into `SessionBudget.outputTokensPerSession`.
- **Resume record**: `output_tokens` and `role_limits`; absent means 8,192 and an empty map.
- **Role settings**: one line when nothing is saved.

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
src/gui/{composer_session,ai_song_flow,role_config_panel,mainwindow}.cpp and headers
tests/orchestration/role_run_limits_check.cpp (new), registered in tests/composer.cmake
tests/gui/{test_role_tool_option,test_role_config_panel}.cpp and the present test of the AI song steps
docs/guides/ai-composer.md, docs/guides/quickstart.md
```

**Structure Decision**: no new product file.

## Complexity Tracking

None.
