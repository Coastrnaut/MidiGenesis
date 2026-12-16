# Implementation Plan: Try another seed for a duplicate variant

**Branch**: `feat/b1000-workspace-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One button in the variant window. It requests a job with one variant and an unused seed through the existing variant job
service, compares the stored result by the existing distinctness key with every stored variant of the task, and with the
offline engine goes on to the next unused seed, at most 3 in all.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets
**Primary Dependencies**: `orch::VariantJobService` (request, next, finish, list), `VariantResult::distinctKey` (MG-1072)
**Storage**: ordinary variant jobs; no new field or format
**Testing**: `backlog.cap_0223.ac07_duplicate_take_try_another_seed` (slot `tryAnotherSeed` of
`test_variant_generation_panel`)
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application
**Performance Goals**: at most 3 short offline runs per use, on the existing worker thread
**Constraints**: provider engines only through the generator the host gave; at most one request per use
**Scale/Scope**: 1 panel, 1 window test

## Constitution Check

*GATE: passed before research and again after design.*

- Offline default and consent: the action needs the same state as Generate, so a provider without consent is never called.
  No automatic repeat with a provider.
- Song safety: variants are stored as candidates; the song is not changed.
- Accessibility: name, description, Tab order. Core stays Qt-free: no core change.

No violation to justify.

## Project Structure

```text
src/gui/variant_generation_panel.h/.cpp        button, seed choice, comparison, bounded repeat
tests/gui/test_variant_generation_panel.cpp    slot tryAnotherSeed
tests/<gui test list>/CMakeLists.txt           CTest name from the record for that slot
```

**Structure Decision**: no service change; the job service already does everything the action needs.

## Complexity Tracking

None.
