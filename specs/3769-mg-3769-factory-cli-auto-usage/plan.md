# Implementation Plan: Factory CLI runner: automatic usage reader (MG-3769)

**Branch**: `feat/mg-3769-factory-cli-auto-usage` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3769-mg-3769-factory-cli-auto-usage/spec.md`

## Summary

`midigenesis_ws factory run|rerun|interleave --auto-usage` fills the runner's existing usage seam (`RunOptions::usage`,
MG-3668) with MG-3662's reader. The midigenesis_ws host builds the reader from the same program the factory route uses
(the found `claude`, or the fake with its test settings) and runs it through the studio route's existing `readUsage`
(the usage report arguments, the route's isolated child environment, the API-key refusal, the 90-second limit, one
usage-log line per attempt, report text never kept). The shared factory command parses the flag and asks the host for
the reader; the Qt-free host offers none and refuses (exit 7). Without the flag nothing new is constructed, so the
runner's typed-reading path is untouched (AC-4). The runner records usage_source `reader` and source_documented false.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang/Apple Clang development platforms)

**Primary Dependencies**: Qt 6 Core (QProcess, in the midigenesis_ws host only); mg_ai (factory runner, reader parser);
no new dependency

**Storage**: files in the run folder: `usage-log.jsonl` (new, append-only, only with the flag), attempt `record.json`

**Testing**: CTest; a Qt test program `factory_auto_usage` (tests/cli/factory) driving `midigenesis_ws` and
`midigenesis` as child processes with the fake Claude Code program (mg_core_tests `fake_claude_cli`)

**Target Platform**: Windows x64 (runs of record), Linux and macOS development builds

**Project Type**: CLI (midigenesis_ws / midigenesis `factory` commands)

**Performance Goals**: one usage report per gate and per settlement (two per cell); the report is bounded by MG-3662's
90-second limit

**Constraints**: Qt-free mg_core unchanged; no network in tests; never the real `claude` in tests; no credentials read

**Scale/Scope**: Factory-200 (about 200 cells, about 400 report runs per run)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. Native toolchains**: C++ and CMake only; the reader uses QProcess, as the studio route does. Pass.
- **II. Offline, Qt-free core**: no change to mg_core; the factory runner (mg_ai) gets one string comparison; the Qt code
  stays in src/qt and src/cli_ws. Zero outbound connections: the reader starts Claude Code only on a run the person
  started with the flag, after consent; the API path and offline paths are unchanged. Pass.
- **III. Safe optional integrations**: opt-in flag, default off; CLAUDE.md's Claude Code rules hold: isolation flags,
  never `--bare`, refuse with an API-key variable set, never read Claude Code's stored credentials (FR-006), usage guard
  (79% weekly stop, five-hour pause), consent, no silent fallback, no automatic resend. Pass.
- **IV. MIDI correctness**: not touched. Pass.
- **V. Proportionate verification**: synthetic tests with the fake program (mocks, never counted as a real model);
  targeted tests plus the product guards once. Pass.
- **VI. Honest claims**: readings are labelled `reader`, source_documented false; nothing estimated. Pass.
- **VII. Privacy**: the usage log holds figures, codes and variable names only; logs hold no secrets. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3769-mg-3769-factory-cli-auto-usage/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/factory-auto-usage.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/factory_batch_cli.h        # UsageReaderMaker type; runFactoryCommand gains an optional maker
src/cli/factory_batch_cli.cpp      # --auto-usage flag, usage text, refusal when the host has no reader
src/cli_ws/factory_host.h/.cpp     # factoryUsageReader(): program (found claude or fake) + CliStudioRoute::readUsage
src/cli_ws/ws_cli.cpp              # passes factoryUsageReader() to runFactoryCommand
src/ai/factory/factory_run.cpp     # source_documented false for usage_source "reader"
tests/cli/factory/test_factory_auto_usage.cpp   # AC-1..AC-5
tests/cli/CMakeLists.txt           # registers cli.factory_auto_usage
docs/cli/README.md                 # the flag
```

**Structure Decision**: the flag lives in the shared command (both programs parse the same options); the process start
lives only in the Qt host, reusing `CliStudioRoute::readUsage` so the report arguments, environment, refusal, limit and
log line are MG-3662's own code rather than a second copy.

## Complexity Tracking

No constitution violations.
