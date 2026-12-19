# Implementation Plan: Role screen facts before a run (MG-1599)

**Branch**: `feat/w1-g025-roles` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free module `orchestration/role_screen` (include/midigenesis/orchestration/role_screen.h,
src/orchestration/role_screen.cpp) with four functions and their text forms: `effectiveRoleRanges` (theory::roleRangeInSong
and theory::tunedRange plus overrides), `roleToolListing` (orch::roleToolEntries in the session binding, or tools off),
`roleExampleOutput` (a stored table keyed by role; "none" for contract-only roles via roleCapability().runnable),
`diffTaskGraphs` (keys and prerequisites of two TaskGraphs). One check program registered as the four backlog tests.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: mg_core only | **Testing**: mg_core_tests `role_screen_check <ac>` |
**Constraints**: Qt-free, no provider | **Scope**: 1 header, 1 source, 1 check, 4 registrations

## Constitution Check

Qt-free core PASS; offline PASS (no provider); no invented data (facts from stored tables and settings) PASS.

## Project Structure

```text
include/midigenesis/orchestration/role_screen.h
src/orchestration/role_screen.cpp
tests/core_standalone/role_screen_check.cpp; tests/core/CMakeLists.txt
```
