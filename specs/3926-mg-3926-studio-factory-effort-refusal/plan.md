# Implementation Plan: The studio's factory views refuse an effort the CLI cannot take (MG-3926)

**Branch**: `feat/reproduce-and-studio-effort` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The effort check of MG-3915 is one shared function beside the Claude Code route facts, used by the factory host, the
studio's Run page and its Ask view, so all three refuse with the same code and words.

**In the joint branch (big gate, 2026-12-23)** this is met by MG-4116's shared check on main, not by a second function:
`mg::qt::factoryProgramRefusal(program, armVersion, effort)` (include/midigenesis/qt/factory_cli_route.h:36,
src/qt/factory_cli_route.cpp:145-163) holds the three effort refusals of MG-3915, and `makeCheckedFactoryCliRoute`
(factory_cli_route.h:40, factory_cli_route.cpp:165) calls it before the route is made. This branch's own function
(`factoryEffortRefusal`) and its test `effortRefusedInBothViews` were left out of the joint branch; nothing of them is
used. The test is `test_factory_claude_check` (tests/gui/test_factory_claude_check.cpp), slot `unlistedEffortRefused`.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (studio), mg_qtsupport (shared by the CLI host and the studio).
**Testing**: `test_factory_claude_check` slot `unlistedEffortRefused` (mg_qt_tests, offscreen, the stand-in Claude Code
with `FAKE_CLAUDE_HELP`; tests/gui/test_factory_claude_check.cpp:206-219); `cli.factory_cli_effort` (MG-3915) unchanged. The whole file was read
(2026-12-23): its other slots name no effort, so they test the flags check (`cli.flags_missing`), not this feature. What
is not tested is in tasks.md (T009-T012).
**Constraints**: no live Claude Code, no spend; mg_core untouched (Qt-free).

## Constitution Check

- Consent and no silent switch: a refusal sends nothing and does not fall back to another route. PASS
- Qt-free core: the shared function lives in mg_qtsupport, not mg_core. PASS

## Files

| Criterion | Code in the joint branch | Test in test_factory_claude_check |
|------|--------|------|
| FR-001 (both views refuse before any send) | Run page: `factoryPanelRoutes` calls `makeCheckedFactoryCliRoute` (src/gui/studio_shell.cpp:1094-1123); Ask view: `cliEnv`'s `arm` calls `factoryProgramRefusal` before a plan is made (src/gui/factory_ask_view.cpp:421) and its `resolve` calls `makeCheckedFactoryCliRoute` (:441); before every song again (src/qt/factory_cli_route.cpp:32) | "level not listed": `unlistedEffortRefused`, Run page `start()` and Ask view `arm()` (not the Ask view's `resolve`). "help unread" and "no `--effort` flag": not in the studio with an effort named (`bothPagesRefuseAMissingFlag` runs `fail` and `empty` with no effort and expects `cli.flags_missing`); only the command line (`cli.factory_cli_effort`): T009 |
| FR-002 (code `factory.cli_effort_unavailable`, the factory host's message) | the one function's three `Error`s (factory_cli_route.cpp:157-160) | the code in both views, "level not listed" only; the message is not compared in either view: T011 |
| FR-003 (one shared rule, no copy) | the factory host (src/cli_ws/factory_host.cpp:87), the Run page and the Ask view all call `makeCheckedFactoryCliRoute` / `factoryProgramRefusal`; no other copy (`git grep cli_effort_unavailable -- src`: factory_cli_route.cpp and the code list in src/ai/factory/factory_run.cpp:229) | by reading |
| FR-004 (no effort named, or a listed level: nothing changes) | only a named effort is checked for the effort (factory_cli_route.cpp:154); with no effort, an unconfirmed isolation flag still refuses with `cli.flags_missing` (MG-4116, the function's last line; `bothPagesRefuseAMissingFlag`) | no effort named: the Ask view's `arm()` passes (`updatedProgramIsAskedAgain`, :169) and the Run page's Plan passes (:167), but no slot shows the Run page's Start or the Ask view's `resolve` passing: T010. A listed level: not in either view: T010 |
| FR-005 (no attempt, nothing sent, no resend or switch) | the refusal returns before the route exists; no fallback route | `nothingSent()` (no record, no attempt folder) in `unlistedEffortRefused`; for the other two refusals: T009 |
| SC-001 (3 cases, both views, same code and message, 0 attempts) | as FR-001 | 1 of 3 cases, code only: T009, T011, T012 |
| SC-002 (both pass cases, both views prepare the route) | as FR-004 | T010 |
| SC-003 (the factory's own effort tests unchanged) | - | `cli.factory_cli_effort` (tests/cli/factory/test_factory_cli_effort.cpp) |

## Project Structure

plan.md, research.md, data-model.md, contracts/effort-refusal.md, quickstart.md, tasks.md.
