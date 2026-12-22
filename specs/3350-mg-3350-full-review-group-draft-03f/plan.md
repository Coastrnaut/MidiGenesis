# Implementation Plan: MG-3350 Each edit turn is judged on the property it requested

**Branch**: `feat/r7-g096-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free analysis function compares one requested property before and after an edit turn and returns met / not met /
unknown with evidence; note change is reported beside it (notes changed, changed region) and never decides.

## Technical Context

**Language**: C++20 | **Dependencies**: mg_core (Composition, TimeMap) | **Storage**: none | **Testing**:
`mg_core_tests edit_turn_check` | **Constraints**: read-only, offline, Qt-free | **Scope**: 1 header, 1 source, 1 check

## Constitution Check

Qt-free core (analysis): PASS. Offline, read-only: PASS. No golden, CLI, MCP or schema change: PASS.

## Project Structure

```text
include/midigenesis/analysis/edit_turn.h
src/analysis/edit_turn.cpp           (globbed: reconfigure)
tests/core_standalone/edit_turn_check.cpp
tests/core/CMakeLists.txt            backlog.mg3350.ac01_pitch_request_met, .ac02_tempo_only_met, .ac03_other_notes_not_met
```

## Complexity Tracking

None.
