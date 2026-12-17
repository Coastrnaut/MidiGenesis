# Implementation Plan: Song factory run control parity (MG-3668)

**Branch**: `feat/mg-3651-factory-batch` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Extends the MG-3656 core runner (`src/ai/factory/`): jobs 1..16 default 8; a usage source asked before every send
(`RunOptions::usage`, default the typed-in `usage.json`; MG-3662 plugs in its reader); the arm's `wall_limit_s`; the
attempt `class` and `next_action` with the run effect per class. The CLI route passes the wall limit to the MG-1206
invoker as its timeout, and the invoker (src/qt/claude_cli.cpp, the allowlisted start site) gains `endProcessTree`: the
child joins a Windows job object closed at the end (kill on close) or, on Linux and macOS, starts in its own process
group ended as a group. The fake claude gets a `hang_tree` mode (it starts one silent copy of itself, writes that pid,
and hangs) so the test can see the grandchild end.

## Technical Context

**Language/Version**: C++20. **Dependencies**: mg_core (factory, cli_send_guard), mg_qtsupport (claude_cli invoker).
**Testing**: `core.factory_run` (classes, usage source at jobs 12 with a 96% plant, wall limit in the arm) and
`cli.factory_cli_route` (fake claude `hang_tree` ended at a 2 s wall limit with its child, refusal and malformed
fixtures). **Constraints**: no new start site in the product; mg_core Qt-free; Windows outputs unchanged for callers
that do not ask for `endProcessTree`.

## Constitution Check

I native toolchains pass; II offline default: no resend, no switch, guard unchanged, pass; III Qt-free core pass; V
targeted tests pass; VI the fake is a mock, pass; VII no content logged, pass. Post-design: pass.

## Project Structure

```text
include/midigenesis/ai/factory.h, src/ai/factory/factory_spec.cpp, src/ai/factory/factory_run.cpp
include/midigenesis/qt/claude_cli.h, src/qt/claude_cli.cpp          (endProcessTree)
src/cli_ws/factory_host.cpp                                         (wall limit, endProcessTree on)
src/cli/factory_batch_cli.cpp                                             (status: class, next action)
tests/tools/fake_claude_cli.cpp                                     (hang_tree mode)
tests/core_standalone/factory_run_check.cpp, tests/cli/factory/test_factory_cli_route.cpp
tests/fixtures/claude_cli/factory_refusal.jsonl
```
