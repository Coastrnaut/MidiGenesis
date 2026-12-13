# Implementation Plan: Three alternatives for chosen bars

**Branch**: `feat/b1000-album-app` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A loop over seeds around the existing scoped regeneration, which already checks that nothing outside the bars changes. The command stores each version as a candidate (as MG-3521 does).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new

**Testing**: CTest `core.part_proposals`; written and compiled, not run in this build phase

**Target Platform**: all | **Constraints**: Qt-free core, offline

## Constitution Check

I Qt-free core: pass. II deterministic: pass, every choice follows from the seed. III modules: no new edge. V test first: each case has its counterexample: pass. VI honest results: pass.
VII privacy: no data leaves the machine: pass.

## Project Structure

```text
include/midigenesis/generators/part_proposals.h, src/generators/part_proposals.cpp   # alternatives
src/cli/studio/studio_part.cpp                                                        # studio part alternatives
tests/core_standalone/part_proposals_check.cpp
```
