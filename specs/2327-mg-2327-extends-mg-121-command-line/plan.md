# Implementation Plan: MG-2327 Documented exit examples asserted

**Branch**: `feat/r7-g095-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A cmake -P test runs the three troubleshooting examples (exit 4 twice, exit 6 once) against the real `midigenesis`
executable and checks the table still names them. No product change.

## Technical Context

**Language/Version**: CMake 3.25 script · **Primary Dependencies**: the `midigenesis` executable ·
**Storage**: files in the test's build folder · **Testing**: `backlog.r8_054.ac04_documented_exit_examples`
(PASS_REGULAR_EXPRESSION "documented_exit_examples: OK"), beside `cli.exit_codes` · **Target Platform**: Windows x64,
Linux, macOS · **Project Type**: CLI test · **Constraints**: offline, no audio, under 2 minutes · **Scale/Scope**: one script

## Constitution Check

- No product or golden change; offline; C++/CMake tooling only (no Python): pass.

## Project Structure

```text
specs/2327-mg-2327-extends-mg-121-command-line/ (spec, plan, research, data-model, contracts/exit-examples.md, quickstart, tasks)
tests/cli/documented_exit_examples.cmake   # new
tests/cli/CMakeLists.txt                   # registration
tests/r6/end_user_paths/honesty-reasons.json  # reason for the new PASS_REGULAR_EXPRESSION test, if the honesty check asks
```

## Complexity Tracking

None.
