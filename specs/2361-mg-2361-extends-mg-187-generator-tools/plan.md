# Implementation Plan: Find the engines of one method family (MG-2361)

**Branch**: `feat/small-4-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

`midigenesis strategies --category C` is on main (`cmdStrategies`, `src/cli/main.cpp`); it had no test. This feature adds one.

## Technical Context

CMake script test on the built program. No product change, stored data or risk area: no research.md, data-model.md or contracts.

## Constitution Check

V (honest verification): not run yet; the log of the first green run is named when it exists. Others untouched. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001 to FR-003, SC-002 | `backlog.r8_088.ac01` | `tests/cli/strategies_by_category.cmake` |
| the tool `engines.search` | slot `engineSearchMatchesRegistry` (MG-187) | `tests/unit/test_mcp_inspection.cpp` |

Not covered: engines that are switched off (the command leaves them out unless asked).

## Project Structure

Registered in `tests/cli/CMakeLists.txt`.
