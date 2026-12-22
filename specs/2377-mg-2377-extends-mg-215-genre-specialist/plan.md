# Implementation Plan: MG-2377 Extends MG-215 Genre specialist

**Branch**: `feat/r7-g132-roles` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test addition only: a Qt-free check program drives the MG-215 genre specialist on an original MGL fixture, approves its
tempo proposal toward a non-best catalog profile through the MG-202 composition state, and checks the review ranking
(list and JSON) against the promised score, the full ranking order, the before/after order changes and a second
requested profile. A planted variant shows the pre-change ranking after the change and must fail.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (orchestration genre specialist, generators genre catalog)
**Storage**: none
**Testing**: CTest, mg_core_tests check program with PASS_REGULAR_EXPRESSION
**Target Platform**: Windows x64 (Linux/macOS dev)
**Project Type**: library test
**Performance Goals**: one fixture, under a second
**Constraints**: no product change; offline; no provider
**Scale/Scope**: one test source, registration, 2 tsv rows

## Constitution Check

- Qt-free core: pass (test links mg_core only). Offline: pass. Approval stays the person's: pass (approve as "user").
- Goldens: none changed. Spec Kit workflow: this folder.

## Project Structure

```text
tests/core_standalone/genre_ranking_change_check.cpp        # new (modes ranking, ranking-planted)
tests/agent_insight.cmake                                    # backlog.r8_104.ac01, ac01_planted
tests/governance/gate_core_step/core-step-dropped-tests.tsv # 2 rows
```

**Structure Decision**: register with this group's other role checks in tests/agent_insight.cmake.

## Complexity Tracking

None.
