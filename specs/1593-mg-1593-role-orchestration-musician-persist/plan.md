# Implementation Plan: Role tool turns and role tools off (MG-1593)

**Branch**: `feat/w1-g025-roles` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

`ComposerSessionService::StartParams` gains `toolTurns` (default `orch::kDefaultRoleToolTurns`); `start()` refuses the two
combinations before anything else, `buildToolPolicy()` sets `maxTurnsPerRole`, a run-log note states the arm, and the
resume record writes/reads `tool_turns`. The panel adds a `sessionToolTurns` spin box (2..8) enabled only with tools on.
The existing coordinator already sends no tool definitions when no tool policy is set (tools off); the test proves it
with the mock provider.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: Qt 6 Widgets, mg_core orchestration | **Storage**: resume record
draft (existing JSON) | **Testing**: QtTest offscreen `test_role_tool_option`, registered as
`backlog.cap_0217.ac01_port_role_tool_option_main_product` | **Target Platform**: Windows x64 | **Project Type**: desktop
application | **Constraints**: mock provider only, no network | **Scale/Scope**: 2 source files, 1 test

## Constitution Check

- Offline default and consent: unchanged (mock provider with session consent in the test). PASS.
- Arms never pooled: the arm label is distinct per run. PASS.
- Qt-free core untouched. PASS.

## Project Structure

```text
src/gui/composer_session.{h,cpp}
tests/gui/test_role_tool_option.cpp
tests/composer.cmake
```

## Complexity Tracking

None.
