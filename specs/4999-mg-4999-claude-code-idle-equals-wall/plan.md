# Implementation Plan: MG-4999 a silent Claude Code call is not stopped before its wall limit

**Branch**: `feat/mg-4998-4999-claude-wait` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The shipped idle limit of the studio's Claude Code program setting becomes 600 000 ms, equal to its wall limit. The
run loop is not touched; the idle check stays, but with that value it never fires before the wall check. The send
window gets one waiting sentence after 300 s without output, through the existing MG-4200 no-output hook of the run
(`noOutputMs`, `onNoOutput`), which today only the factory uses.

## Technical Context

**Language/Version**: C++20, Qt 6 (studio route and window only; mg_core untouched)
**Primary Dependencies**: src/qt (Claude Code route), src/gui (send window)
**Storage**: none new; calls.jsonl unchanged
**Testing**: Qt Test with the fake claude (`mg_core_tests fake_claude_cli`), offscreen; new tests
`backlog.mg4999.*`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop app
**Constraints**: never a second start; no real `claude`, no provider; MG-4848 owns claude_cli.cpp's process start,
run loop and end and cli_studio_route.cpp's askProgram/usage lines (agreed 2026-12-25: this feature stays off them)
**Scale/Scope**: two header values, one route setter, one window sentence

## Constitution Check

- I, II: native toolchain; offline tests with a stand-in. Pass.
- III: optional integration stays opt-in and announced; nothing sent again by itself. Pass.
- V: a test and a plant per scenario. Pass.
- VI: the claim is only that a silent call is not stopped; no speed claim. Pass.
- VII: the record keeps the system prompt as a hash (unchanged). Pass.
Post-design: unchanged.

## Project Structure

```text
include/midigenesis/qt/cli_studio_route.h   # CliProgram: idleTimeoutMs = 600000, noOutputMs = 300000; route setter
src/qt/cli_studio_route.cpp                 # send(): passes noOutputMs and the window's notice to the run
src/gui/cli_send_preview.{h,cpp}            # the waiting sentence, once per long silence, never after Stop or the end
tests/qt/test_claude_cli_mg4999_idle_wall.cpp   # route: silent longer than the old idle limit, one start; defaults equal; wall stop
tests/gui/test_cli_send_preview.cpp         # window: the sentence after each scaled silence; not with early output
tests/qt/CMakeLists.txt, tests/gui/CMakeLists.txt  # add_test backlog.mg4999.*
```

Other routes: the factory route sets its idle limit to its wall limit (factory_cli_route.cpp:42) and already tells
about silence (MG-4200); unchanged. The experiment cell provider (claude_cli_provider, research lanes) keeps the run
default of claude_cli.h:31 (120 s); out of scope, named for the lead.

## Complexity Tracking

None.
