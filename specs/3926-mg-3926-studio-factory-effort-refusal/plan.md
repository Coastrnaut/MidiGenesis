# Implementation Plan: The studio's factory views refuse an effort the CLI cannot take (MG-3926)

**Branch**: `feat/reproduce-and-studio-effort` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The effort check of MG-3915 moves out of the factory host into one shared function beside the Claude Code route facts
(`factoryEffortRefusal`, mg_qtsupport). The factory host, the factory ask view and the studio window's factory panel
routes call it before building the route, so all three refuse with the same code and words.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio), mg_qtsupport (shared by the CLI host and the studio).
**Testing**: `test_factory_ask` slot `effortRefusedInBothViews` (mg_qt_tests, offscreen, planted CliProgram with the fake
Claude Code); `cli.factory_cli_effort` (MG-3915) unchanged.
**Constraints**: no live Claude Code, no spend; mg_core untouched (Qt-free).

## Constitution Check

- Consent and no silent switch: a refusal sends nothing and does not fall back to another route. PASS
- Qt-free core: the shared function lives in mg_qtsupport, not mg_core. PASS

## Files

| File | Change |
|------|--------|
| include/midigenesis/qt/factory_cli_route.h, src/qt/factory_cli_route.cpp | `factoryEffortRefusal(program, effort)` |
| src/cli_ws/factory_host.cpp | the inline MG-3915 checks replaced by the shared function (same words) |
| src/gui/factory_ask_view.cpp | refusal before the route facts are built |
| src/gui/studio_shell.cpp, src/gui/studio_shell.h | the same in `factoryPanelRoutes`, now declared so the test can call it |
| tests/gui/test_factory_ask.cpp | slot `effortRefusedInBothViews` |

## Project Structure

plan.md, research.md, data-model.md, contracts/effort-refusal.md, quickstart.md, tasks.md.
