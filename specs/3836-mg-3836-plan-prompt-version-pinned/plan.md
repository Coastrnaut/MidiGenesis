# Implementation Plan: Plan prompt version named in the experiment arms and the factory (MG-3836)

**Branch**: `feat/g-guard-default` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The plan-rule arms name their prompt version in each request: version 1 in the first requests, version 2 in the repair turn, which are
the versions whose bytes they send today. The shared default gets one home and a switch for tests, so that a test can move it. The
factory needs no change; the test holds that its requests do not depend on the default. `research.md` holds the X3/X4 check.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: none new
**Storage**: N/A
**Testing**: CTest, `core.plan_prompt_version_pinned` in `mg_core_tests`
**Target Platform**: Windows x64 (Linux and macOS compile the same code)
**Project Type**: Qt-free library
**Performance Goals**: none
**Constraints**: no request byte changes; offline
**Scale/Scope**: 4 arm requests, 1 test batch, 7 prompt versions

## Constitution Check

- I Native toolchains: C++20 and CMake, no Qt in the core. Pass.
- II Local, offline, deterministic core: no provider is contacted, no request changes. Pass.
- Preserved fixtures: the hashes from before the change are literals in the test. Pass.
- After the design: unchanged, pass.

## Project Structure

### Documentation (this feature)

`spec.md`, `plan.md`, `research.md`, `data-model.md`, `contracts/version-rule.md`, `quickstart.md`, `tasks.md`, `checklists/`

### Source Code (repository root)

- `include/midigenesis/orchestration/llm_song_plan.h`, `src/orchestration/llm_song_plan.cpp`: the shared default and its test switch
- `include/midigenesis/orchestration/plan_rule_arms.h`, `src/orchestration/plan_rule_arms.cpp`: the arms name their versions
- `tests/core_standalone/plan_prompt_version_check.cpp`, `tests/prompt_kit.cmake`: the test

**Structure Decision**: existing files; one new test program.

## Complexity Tracking

No violation. The test switch is a process-wide value because the default is read where options are made, in many places.
