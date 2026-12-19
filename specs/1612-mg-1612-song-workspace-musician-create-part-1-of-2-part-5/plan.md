# Implementation Plan: Branch from a favourite without stopping playback

**Branch**: `feat/w1-g006-workspace` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free action creates an alternative branch from a named version (MG-381 service call), makes it the session view's
active branch and leaves the shared playback state untouched (it only reads it). Refusals leave the view unchanged.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (workspace service, core transport state)

**Storage**: one branch record and its event (as MG-381)

**Testing**: CTest `backlog.cap_0223.ac05_branch_create_keeps_playing_take` (mg_core_tests, Qt-free)

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none

**Constraints**: Qt-free core; offline; playback never changed by the action

**Scale/Scope**: one header, one source, one test

## Constitution Check

- I (Qt-free core): mg_core only, no Qt. Pass.
- II (offline, deterministic): no network; same inputs give the same result. Pass.
- III, IV (modules, MIDI correctness): existing workspace and transport modules reused; note fields kept exactly. Pass.
- V (proportionate verification): one named test with planted cases and refusals. Pass.
- VI (honest results): every refusal names its reason; nothing is claimed beyond the test. Pass.
- VII (privacy, provenance): nothing sent or collected; versions record the person. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/workspace/favourite_branch.h, src/workspace/favourite_branch.cpp
tests/core_standalone/favourite_branch_check.cpp, tests/workspace_alternatives.cmake
```

## Complexity Tracking

No violation.
