# Implementation Plan: Comp parts from several draft takes

**Branch**: `feat/w1-g006-workspace` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free comp session in the workspace module reads a target branch head and 2..8 take branch heads, builds the comp by
picks (track, bar range, take), accepts edits, auditions the comp through the shared transport state (candidate audition,
content key = the comp's content hash) and on accept stores exactly one manual-edit version by the person, prepared against
the head the session started from, only when the current comp content was auditioned.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (workspace service, document bridge, core transport state)

**Storage**: one version through `DocumentBridge::commitEnvelope`; nothing before accept

**Testing**: CTest `backlog.cap_0223.ac04_comp_takes_then_accept` (mg_core_tests, Qt-free, in-memory workspace)

**Target Platform**: all; Windows x64 is the record platform

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none

**Constraints**: Qt-free core; offline; no writes before accept; refusals store nothing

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
include/midigenesis/workspace/take_comp.h, src/workspace/take_comp.cpp
tests/core_standalone/take_comp_check.cpp, tests/workspace_alternatives.cmake
```

## Complexity Tracking

No violation.
