# Implementation Plan: A test program started directly is guarded too

**Branch**: `feat/mg-4741-4742-test-guards` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4742-mg-4742-direct-test-start-guard/spec.md`

## Summary

The three test runners already share one start routine that makes a direct start harmless (no window, no dialog). It also sets
`MG_NO_LIVE_CALLS=1` unless the person gave exactly `0`. The three workflow files set the variable at the top. The check of the
configured test list learns the second list of settings and reads the workflow files.

## Technical Context

**Language/Version**: C++20; CMake script for the two checks; GitHub Actions workflow files

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest: `core.direct_start_guard` (new, starts the runners), `governance.no_live_calls_env` (extended), the check program's
self-test

**Target Platform**: Windows x64 of record; Linux x64 and macOS arm64

**Project Type**: test tooling of a desktop program

**Performance Goals**: one environment read at each runner start

**Constraints**: a test that switches the guard inside its own run keeps working; no program is started that could reach a real model
or a stored key; no change to the meaning of the variable in the product

**Scale/Scope**: 1 header, 1 runner main file, 1 check, 2 CMake scripts, 3 workflow files, 2 guides

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: same rule on all three platforms |
| II Local-first core | Pass: product code is not touched |
| III Safe optional integrations | Pass: turning the guard off needs an explicit act and is announced |
| V Honest verification | Pass: each rule has a planted fault; programs outside the runners are listed, not claimed |
| VII Privacy | Pass: reduces access to real models and stored keys |

Re-check after design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4742-mg-4742-direct-test-start-guard/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
  contracts/direct-start.md
  checklists/
```

### Source Code (repository root)

```text
tests/support/mg_headless.h                          sets the guard at the start
tests/support/mg_test_runner_main.cpp                option --live-call-guard
tests/governance/no_live_calls/direct_start.cmake    starts the runners with six values (new)
tests/governance/no_live_calls/no_live_calls.cmake   planted unset; workflow files and planted copies
tests/r6/end_user_paths/end_user_paths.cmake         registers core.direct_start_guard
tools/repo_check/checks/no_live_calls.cpp            reads ENVIRONMENT_MODIFICATION
.github/workflows/{windows,linux,macos}-ci.yml       the variable at the top
docs/guides/ai-composer.md  docs/guides/build.md     how to turn it off; the rule
```

**Structure Decision**: extend the places that already do each job.

## Complexity Tracking

No violations.
