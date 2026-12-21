# Implementation Plan: The tool-safety fuzz run ends without a stack overflow

**Branch**: `feat/g-lab-3` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The independent parser of the fuzz gets a named bound of 128 levels instead of 100,000. One new mode of the existing fuzz check
program gives it 90,000 levels, checks both sides of the bound and runs the fuzz over all tools.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: `mg::studio` tool-safety functions, `mg::mcp` message reader
**Storage**: none
**Testing**: `backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth`; unchanged: `core.r6_schema_fuzz`,
`governance.r6_fuzz_oracle_selftest`, `cli.r6_toolsafety_fuzz`
**Target Platform**: Windows, Linux, macOS; the Qt-free core build registers it too
**Project Type**: one bound in the studio command library and one test mode
**Performance Goals**: the new test under 5 min; the parser stops earlier than before
**Constraints**: fuzz outputs byte-identical; the independent parser shares no code with the product's reader; offline
**Scale/Scope**: 1 constant, 1 test mode of about 50 lines

## Constitution Check

*GATE: passed before research and again after design.*

- C++ and CMake only. Qt-free. No provider call; the fuzz uses recording handlers and a scripted mock.
- No recorded output changes. No violation to justify.

## Project Structure

```text
src/mcp/studio/studio_toolsafety.h           the bound, kOracleMaxDepth
src/mcp/studio/studio_toolsafety_oracle.cpp  the parser uses it
tests/r6/toolsafety/fuzz/fuzz_check.cpp      mode `depth`
tests/r6/toolsafety/fuzz/fuzz.cmake          CTest entry
```

**Structure Decision**: the bound stands in the header so that the test checks both sides of the same number.

## Complexity Tracking

None.
