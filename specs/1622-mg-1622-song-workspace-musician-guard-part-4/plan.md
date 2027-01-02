# Implementation Plan: An agent with shell access cannot change a lock

**Branch**: `feat/night-group-2` | **Date**: 2026-12-22, rewritten 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

A test and no product change: the refusal with the flag moved to MG-4632 (a6483610f6 had taken it out of src/workspace/service.cpp again).
The commits 9896727ad6, b09dabb2a4 and a6483610f6 are taken over as their common result, the test file; 83c0c47f15 is taken over whole.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (src/workspace) | **Storage**: unchanged | **Testing**: core standalone check |
**Constraints**: Qt-free; offline | **Scale/Scope**: small

## Constitution Check

No product change; stored versions unchanged; Qt-free; offline; no provider, spend or metric rows. PASS.

## Project Structure

```text
tests/core_standalone/agent_lock_guard_check.cpp   # new
tests/workspace/CMakeLists.txt                     # registers it
tests/tiers.cmake                                  # agent markers of the calling shell never reach a test
```

## Complexity Tracking

None.
