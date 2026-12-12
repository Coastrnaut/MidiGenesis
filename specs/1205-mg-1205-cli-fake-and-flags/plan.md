# Implementation Plan: MG-1205 CLI fake executable and flag check

**Branch**: `feat/mg-1205-1209-cli-adapter` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1205-mg-1205-cli-fake-and-flags/spec.md`

## Summary

Add (1) a Qt-free flag table and help-text flag check to the core provider contract area
(`include/midigenesis/ai/claude_cli.h`, `src/ai/provider/claude_cli_flags.cpp`), (2) a fake `claude` test program
`fake_claude_cli` in the Qt-free test runner `mg_core_tests` (`tests/tools/fake_claude_cli.cpp`) that replays recorded
stream-json fixtures (`tests/fixtures/claude_cli/*.jsonl`) and records how it was started, and (3) the test
`test_claude_cli_flags` (Qt test runner, because MG-1206..1209 tests that drive the fake through a child process share
its fixture defines) that proves the acceptance rows.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake 3.28+
**Primary Dependencies**: `mg::Json` (core JSON), the consolidated test runners (`mg_test_program`), Qt Test for the test
**Storage**: fixture files under tests/fixtures/claude_cli/; the fake's record file in a test temp folder
**Testing**: `ctest -R "^test_claude_cli_flags$"`; the fake is exercised by the same test as a child process
**Target Platform**: Windows x64 of record; Linux and macOS build the same code (no platform macro in the new code
except the fake's sleep, which uses std::this_thread)
**Project Type**: library + test program
**Performance Goals**: the flag test runs in under 30 s (SC-006)
**Constraints**: mg_core stays Qt-free (flag check uses only std and mg::Json); the fake opens no network connection,
starts no program and reads only its fixture; no credential value in any record (Q6); no 64-hex literals in tests (pins
manifest)
**Scale/Scope**: 1 header (shared by group A), 1 core source, 1 test program, 1 test, ~10 fixture files

## Constitution Check

- I Native toolchains: C++/CMake only, no Python. PASS.
- II Local-first, offline, deterministic core: the flag check is pure text analysis; the fake never contacts anything;
  mocks are labelled (`mock: true`). PASS.
- III Safe optional integrations: the CLI backend is opt-in (owner Q2: experiment lanes with `--backend cli` only); this
  feature adds no entry point. PASS.
- V Test-first: the test is written with the fixtures before the check and the fake. PASS.
- VI Honest claims: the real `--help` finding is recorded as captured (version, date, flags absent), no claim beyond it.
  PASS.
- VII Privacy: fixtures are hand-written; credential variables redacted in the fake's record. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1205-mg-1205-cli-fake-and-flags/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/flag-report.md, contracts/fake-claude.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/claude_cli.h        flag table, flag report (later group A features extend this header)
src/ai/provider/claude_cli_flags.cpp       cliBackendFlags(), checkCliHelp(), flagReportJson()
tests/tools/fake_claude_cli.cpp            mg_core_tests program "fake_claude_cli"
tests/fixtures/claude_cli/                 recorded stream-json fixtures (hand-written)
tests/qt/test_claude_cli_flags.cpp         acceptance test (fake as child process + flag check)
tests/qt/CMakeLists.txt                    registers fake_claude_cli; MG_FAKE_CLAUDE* defines for test_claude_cli*
```

**Structure Decision**: the Qt-free pieces sit in `src/ai/provider` beside the provider contract (mg_core unit mg_ai);
the fake is a Qt-free program of `mg_core_tests`, started by tests as `mg_core_tests fake_claude_cli ...` (the same
pattern as `mock_worker`).

## Complexity Tracking

None.
