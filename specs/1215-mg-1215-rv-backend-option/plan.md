# Implementation Plan: real_validation backend option (MG-1215)

**Branch**: `feat/mg-1215-1219-rv-cli` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`mg_real_run` gains `--backend api|cli`. A small CLI section in `tests/tools/real_validation.cpp` parses the CLI
options into one `CliBackend` settings value, runs the MG-1209 auth preflight, and (1) gives `ChainBuilder` a third
adapter configuration (`ClaudeCodeCliConfig`, entry point `experiment_cli`, a CLI wire guard as the inner guard that
writes the wire lines and the `cli-cells.jsonl` records with no spend file) and (2) gives fullsong's tool_use windows
and aisong's role loops the MG-1212 runner (`makeCliToolLoopRunner`) with the bridge `mg_real_run tool-bridge`. Full
song tool loops need a runner seam in `orch::FullSongOptions` (one optional `std::function`, null = today's
`ai::runToolLoop`). `--loop-turn-budget` sets the loop limit on both backends. `mg_cli_bridge` is linked into
`mg_real_validation`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_real_validation, mg_cli_bridge (group B), mg_qt Claude CLI
provider (group A), Qt 6 Core | **Storage**: `<out>/result.json`, `<out>/wire.jsonl`, `<out>/cli-cells.jsonl` |
**Testing**: new `tests/qt/test_real_validation_cli.cpp` (in-process `mgrv::run`, group A and B fakes) |
**Target Platform**: Windows of record; Linux/macOS build | **Constraints**: never the real `claude`; no key, share or
key ring on the CLI backend; API path byte-identical apart from the added fields | **Scale/Scope**: about 500 lines in
real_validation.cpp, one seam line in full_song_workflow, one test file

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only |
| II Offline core | Pass: mg_core gains only a std::function seam (no Qt, no network); the CLI code lives in the test tree tool |
| III Safe integrations | Pass: CLI only with explicit `--backend cli` (Q2); no silent switch; no resend |
| V Test-first | Pass: fake programs, `mock: true`, offline tests |
| VII Privacy | Pass: no credential read (Q6); records hold hashes only (Q7); isolation recorded (Q8) |

## Project Structure

```text
tests/tools/real_validation.cpp / .h     # options, CliBackend, CLI chain, wire guard, records, tool-bridge command
include/midigenesis/orchestration/full_song_workflow.h, src/orchestration/full_song_workflow.cpp  # loop runner seam
tests/qt/CMakeLists.txt                  # link mg_cli_bridge; new test target defs (fake program paths)
tests/qt/test_real_validation_cli.cpp    # MG-1215..1219 tests (one file, shared by the group)
```

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Runner seam in FullSongOptions | fullsong tool loops call ai::runToolLoop directly | refusing tool_use on the CLI would leave gen-t (census wiring) out |
| Separate CLI wire guard | the API WireGuard books worst cases to spend files | reusing it would charge the key ring (Q3, MG-1217) |
