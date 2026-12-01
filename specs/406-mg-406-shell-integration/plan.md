# Implementation Plan: MG-406 Shell integration

**Branch**: `worktree-agent-af76bc302c08bd6af` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): `include/midigenesis/shell/integration.h`, `src/shell/integration.cpp`:
`kStudio2IsDefault` (the recorded gate outcome), `kDefaultShell`, `chooseShell(args)` (`--shell=<name>` or
`--shell <name>`, last wins, names `classic`/`studio2` case-insensitive; unknown -> default plus the requested name),
`unknownShellMessage`, `preferenceRules()` / `preferenceRule(key)` (longest-prefix rule: shared or per shell, with a
note), `dockStateKey(shell)` (`window/state` for classic, `window/studio2/state` for Studio 2.0), `Reach`
(`same-menu-command`, `merged-dock`, `missing`) and `ParityReport` (rows, missing count, passes).

Qt: `src/gui/main.cpp` uses `chooseShell` (no other startup change) and shows the unknown-name message;
`MainWindow::saveLayout/restoreLayout` use `dockStateKey(shellName())`; `MainWindow::Options::shell` stays empty =
classic for windows built in code (FR-007). `StudioDocument::displayToken` derived from `committedRevisionToken` with
the header documenting the two questions they answer.

Tests: `core.shell_integration` (startup table of at least 8 command lines, preference table, dock key, parity report
counting); `test_shell_parity` (RUN_SERIAL; classic and Studio 2.0 windows with the same settings: every named menu-bar
command of classic is in a Studio 2.0 menu with the same keys, default and overridden; every classic dock reachable or
redirected to its merged dock; theme choice, reduced motion and key overrides carried both ways; dock arrangement kept
per shell; offline Studio 2.0 builds no provider chain; mock compose, provider check and composer session from Studio
2.0 recorded by the one factory; end-to-end journey on a song workspace with reopen). The parity summary is printed by
the test and recorded in `docs/round3/ux/shell-parity.md`.

## Technical Context

C++20 /W4 /WX; Qt 6 Widgets; offscreen QPA. No network (mock adapters only; fake key containing FAKE). Regression:
shell, keyboard, focus, provider entry point and studio smoke tests.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (integration module has no Qt) |
| III Offline by default | Pass (mock adapters; offline builds nothing) |
| V Test-first | Pass (red phase recorded) |
| VI Honest claims | Pass (automated parity, no usability claim) |
| Studio 2.0 rules (flag until parity) | Pass (default flips only if the gate passes, recorded) |

## Project Structure

```text
include/midigenesis/shell/integration.h, src/shell/integration.cpp
src/gui/main.cpp, src/gui/mainwindow.cpp, src/gui/document.{h,cpp}
tests/core_standalone/shell_integration_check.cpp, tests/gui/test_shell_parity.cpp, tests/shell.cmake
docs/round3/ux/{shell-parity.md,capability-map.md,keyboard.md}; docs/round3/research/mg-406-shell-integration.md
sources S768, S769
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
