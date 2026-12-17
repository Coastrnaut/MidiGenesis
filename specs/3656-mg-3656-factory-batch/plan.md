# Implementation Plan: Song factory batch runner over Create (MG-3656)

**Branch**: `feat/mg-3651-factory-batch` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free factory core in mg_core (`include/midigenesis/ai/factory.h`, `src/ai/factory/`) holds the arm and pool
readers, the run folder (pin, status, usage, consent, PAUSE/STOP, cells/attempts), the runner (bounded worker threads,
guards before every send, records before display, no resend), the join_turns seam rule and a scripted mock route. Routes
sit behind one interface (`FactoryRoute`: identity plus one `ai::ModelProvider` per worker plus the raw stream of the
last send). The command code (`src/cli/factory_batch_cli.cpp`) is compiled into `midigenesis` (mock route only) and into
`midigenesis_ws` (mock plus the Claude Code CLI route in `src/cli_ws/factory_host.cpp`, which wraps the MG-1208
`ClaudeCodeCliProvider`; no new process start in the product). MG-3655 adds an `api` route to the same interface.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets).
**Primary Dependencies**: mg_core (`ai/verbs.h` Create request, `ai/cli_send_guard.h` reading rules and constants,
`ai/provider.h`, `ai/claude_cli.h` stream parsing, `core/json.h`, `core/platform.h` atomic save); Qt only in the
midigenesis_ws route (`qt/claude_cli.h`).
**Storage**: the run folder (contracts/factory.md).
**Testing**: `core.factory_run` (Qt-free test program over the core and the mock route: concurrency bound, PAUSE/STOP,
usage stale/unknown/five-hour/weekly, spend refusal, 429, uncertain skip, rerun, dry run, cap, join_turns kinds and
held seam, mixed refusal) and `qt.factory_cli_route` (midigenesis_ws command path with the fake claude by absolute path:
consent, fresh reading per send, stale pause, usage-limit stop, multi-turn flagged).
**Target Platform**: Windows of record; portable code.
**Constraints**: mg_core stays Qt-free and network-free; no new process launch (threat model allowlist unchanged); no
real call in tests; zero outbound connections.
**Scale/Scope**: up to 9,999 cells, jobs 1..16 (default 8).

## Constitution Check

- I Native toolchains: CMake targets only. Pass.
- II Offline default: nothing is sent before consent and a fresh reading; the mock never counts as a model; no silent
  fallback or switch; no automatic resend. Pass.
- III Modular: core logic Qt-free; the CLI route stays in the Qt host. Pass.
- IV MIDI: not touched (post-step is MG-3657). Pass.
- V Proportionate verification: two targeted tests. Pass.
- VI Honest claims: records say mock; joined replies are flagged derivatives. Pass.
- VII Privacy: replies and streams stay in the run folder; records hold hashes; no credentials read. Pass.

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/factory.h
src/ai/factory/factory_spec.cpp      (arm, pool, label, mock script)
src/ai/factory/factory_run.cpp       (run folder, runner, guards)
src/ai/factory/factory_join.cpp      (join_turns)
src/cli/factory_batch_cli.cpp + .h         (commands, shared by both hosts)
src/cli/main.cpp                     (dispatch `factory`)
src/cli_ws/factory_host.cpp + .h     (cli route over ClaudeCodeCliProvider)
src/cli_ws/ws_cli.cpp                (dispatch `factory`)
src/CMakeLists.txt, src/cli_ws/CMakeLists.txt
tests/core/core/test_factory_run.cpp, tests/core/CMakeLists.txt
tests/qt/test_factory_cli_route.cpp, tests/qt/CMakeLists.txt
docs/cli/README.md
```
