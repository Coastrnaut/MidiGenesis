# Implementation Plan: Every test program is guarded when it is started by hand

**Branch**: `feat/mg-4879-every-test-program-guarded` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4879-mg-4879-every-test-program-guarded/spec.md`

## Summary

The rule for `MG_NO_LIVE_CALLS` moves from the runners' start routine to one small shared header. A file that applies it before `main()`
is compiled once, and CMake links it into every program of the tests folder outside the three runners, at the end of the
configure step. The runners keep their own start routine, which knows the command line and follows `0` only for the named paid path.
CMake also writes a list of all programs. A CTest check reads it, looks for the guard in each file and asks each guarded program for its report.

## Technical Context

**Language/Version**: C++20; CMake script

**Primary Dependencies**: none new; the guard uses the C++ standard library only, so independent checkers stay independent

**Storage**: none

**Testing**: CTest: `core.test_program_guard` (new), `core.direct_start_guard` (extended), `test_hybrid_run` (extended)

**Target Platform**: Windows x64 of record; Linux x64 and macOS arm64

**Project Type**: test tooling of a desktop program

**Performance Goals**: one environment read per program start; two short starts per test program in the check (about 130)

**Constraints**: nothing printed when the variable is `1`; the check never starts a program without the guard's text; no product or
developer tool is changed; no new compile per program

**Scale/Scope**: 1 header, 1 source file, 1 CMake module, 1 check script; changes to the runner's start, `hybrid_run`, 1 test, 1 script, 2 guides

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: same rule on all three platforms; the start order is handled per compiler |
| II Local-first core | Pass: product code is not touched, `mg_core` links nothing new |
| III Safe optional integrations | Pass: only a named paid path opens the guard, and it is announced |
| V Honest verification | Pass: each rule has a planted fault; scripts and tools that stay outside are named |
| VII Privacy | Pass: reduces access to stored keys and real models |

Re-check after design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4879-mg-4879-every-test-program-guarded/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
  contracts/test-program-guard.md
  checklists/
```

### Source Code (repository root)

```text
tests/support/live_call_start.h                              the rule and the report (new)
tests/support/live_call_start.cpp                            applies it before main() (new)
tests/support/mg_headless.h                                  runners use the rule with their command line
tests/cmake/MidiGenesisTestPrograms.cmake                    links the guard, writes the program list (new)
tests/CMakeLists.txt                                         includes the module, registers the check
tests/governance/no_live_calls/test_program_guard.cmake      the check (new)
tests/governance/no_live_calls/direct_start.cmake            0 is followed only for the named paid path
tests/tools/hybrid_run.cpp                                   0 opens only its own local port
tests/qt/test_hybrid_run.cpp                                 the same command as a person starts it, against the stand-in server
docs/guides/build.md  docs/guides/ai-composer.md             the rule
```

**Structure Decision**: one header for the rule, one CMake module for "every program".

## Complexity Tracking

No violations.
