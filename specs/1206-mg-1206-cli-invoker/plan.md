# Implementation Plan: MG-1206 CLI invoker

**Branch**: `feat/mg-1205-1209-cli-adapter` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free builders in the core provider area build the command line and the child environment by rule
(`buildCliArgs`, `buildCliEnvironment`, `isCredentialVariable` in include/midigenesis/ai/claude_cli.h,
src/ai/provider/claude_cli_args.cpp). The Qt service layer (include/midigenesis/qt/claude_cli.h,
src/qt/claude_cli.cpp) starts one child with QProcess in a fresh cell folder, writes the prompt to standard input,
reads its output with wall-clock, idle, size and cancel limits, stops only its own child, optionally saves the output
to a transcript folder with its SHA-256, and returns a CliRunResult. Tests drive the fake from MG-1205.

## Technical Context

**Language/Version**: C++20, CMake 3.28+
**Primary Dependencies**: mg_core (Json, Result, provider failure types), Qt Core (QProcess, QTemporaryDir,
QCryptographicHash, QProcessEnvironment) in mg_qtsupport
**Storage**: cell folder under the system temporary folder (removed); optional transcript file in a caller folder
**Testing**: `test_claude_cli_invoker` (Qt test) against `mg_core_tests fake_claude_cli`
**Target Platform**: Windows x64 of record; Linux/macOS compile the same code (QProcess is portable)
**Project Type**: library (service layer)
**Performance Goals**: stop within 1.5 s of a 1 s limit; cancel polled every 50 ms
**Constraints**: Qt-free builders; no credential variable in the child; never `--bare`; own PID only; no file read
outside the fixture/transcript paths; user prompt only on stdin
**Scale/Scope**: 2 headers, 2 sources, 1 test, 2 fixtures

## Constitution Check

- I Native toolchains: C++/CMake. PASS.
- II Offline default and Qt-free core: builders are Qt-free; the process start is in the optional Qt layer; nothing runs
  unless a lane explicitly chose the CLI (owner Q2), enforced by MG-1208's factory rule. PASS.
- III Safe integrations: allow-listed environment, empty cell folder outside any repository, bounded run, own-PID stop.
  PASS.
- V Test-first: tests on the fake first. PASS.
- VII Privacy: credential variables never copied (Q6); output saved only to a caller-given out/ folder with its hash
  (Q7). PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/claude_cli.h       + CliInvocation, CliOptionalSupport, buildCliArgs, buildCliEnvironment,
                                            isCredentialVariable, cliIsolationVariables
src/ai/provider/claude_cli_args.cpp       builders (Qt-free)
include/midigenesis/qt/claude_cli.h       ClaudeCliConfig, CliRunResult, runClaudeCli
src/qt/claude_cli.cpp                     QProcess runner
tests/qt/test_claude_cli_invoker.cpp      acceptance tests (fake)
```

## Complexity Tracking

None.
