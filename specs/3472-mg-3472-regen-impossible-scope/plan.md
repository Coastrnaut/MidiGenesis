# Implementation Plan: A regeneration that cannot be done is refused

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The regeneration keeps one entry for each track, refuses covered scopes before it starts, and compares the entries with the two versions before it hands the result over.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new

**Testing**: CTest `core.regen_impossible_scope`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core, offline

## Constitution Check

I Qt-free core: pass. II deterministic: pass, every choice follows from the seed. III modules: no new edge. V test first: each case has its counterexample: pass. VI honest results: pass.
VII privacy: no data leaves the machine: pass.

## Project Structure

```text
include/midigenesis/generators/edit.h, src/generators/edit.cpp   # entries, refusal, comparison
tests/core_standalone/regen_impossible_scope_check.cpp
```
