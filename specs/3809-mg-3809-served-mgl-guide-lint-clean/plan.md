# Implementation Plan: The served MGL guide shows only lint-clean examples

**Branch**: `feat/g-critique-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3809-mg-3809-served-mgl-guide-lint-clean/spec.md`

## Summary

The command `midigenesis mgl examples` and the MCP guide resource serve the corrected reference that MG-3792 already built and pinned.
The older reference stays in the core for the plan prompt versions that carry it. One new test reads both served texts and lints
every example in them.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest `mgl.served_guide_examples_lint_clean`, plus the existing prompt hash suites, MCP goldens and drift checks

**Target Platform**: every platform of the core

**Project Type**: library, command line and MCP server

**Performance Goals**: the test ends within its 300 second limit

**Constraints**: no prompt byte changes; each hash value is written in one header only; offline

**Scale/Scope**: 2 call sites, 1 generated page, 1 masked hash name in the MCP goldens

## Constitution Check

- I Native toolchains: C++20 and CMake only. Pass.
- II Local, offline, deterministic core: no request; prompts unchanged. Pass.
- V Proportionate, honest verification: one new test with one planted regression; existing pins guard the prompts. Pass.
- Preserved fixtures: the MCP goldens keep their tokens; the token now stands for the served text's hash. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/3809-mg-3809-served-mgl-guide-lint-clean/
src/cli/mgl_cli.cpp                          the command prints the corrected reference
src/mcp/resources.cpp                        the guide resource and its description
include/midigenesis/mgl/examples.h           comments: who reads which text
tests/resources/generated/reference/mgl/model-reference.md   regenerated page
tests/mgl/served_guide_examples_check.cpp    the new test
tests/cmake/mcp_stdio_test.cmake, tests/repo_check/r6-284/*.cmake   the masked hash is the served one
tools/repo_check/checks/model_ref_single_source.cpp   both hashes live in one header only
tests/{core_standalone/mcp_check,unit/test_mcp_resources,r6/mgl_parity/reference_check}.cpp   expect the served text
docs/mgl/README.md, docs/mgl/grammar.md, docs/mcp/README.md   which text is served
```

**Structure Decision**: serve the existing corrected text at the two call sites. No new accessor, because two names for one text would
hide which one a caller gets.

## Complexity Tracking

No constitution violation.
