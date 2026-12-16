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

**Constitution Check, again with `/speckit-plan` on 2026-12-13, after the corrections:** I same code on all platforms, Qt only in the window: pass. II offline, same seed and same input give the same result: pass. III no new edge between modules: pass. IV locked notes are compared before and after: pass. V tests were written with a counterexample for each rule, not run in this phase: pass so far, proof at the final test run. VI a report that differs from the song is an error: pass. VII no data leaves the machine, no new source: pass.

## Project Structure

```text
include/midigenesis/generators/edit.h, src/generators/edit.cpp   # entries, refusal, comparison
include/midigenesis/orchestration/variant_jobs.h, src/orchestration/variants/variant_jobs.cpp   # the reason of a failed offline variant
src/gui/variant_generation_panel.cpp   # shown in the list of variants
tests/core_standalone/regen_impossible_scope_check.cpp
```
