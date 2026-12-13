# Implementation Plan: Pairs of close strategies listed for review

**Branch**: `feat/b1000-workspace-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

A second named distance (0.40) and one more section in the diversity report that the catalog program already writes. All
distances are measured already; only the selection and the text are new.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: `seedSetDistance`, `GeneratorRegistry::list` (MG-253)
**Storage**: the generated report tests/resources/generated/catalog/semantic-diversity.md
**Testing**: `backlog.cap_0514.ac03_close_pairs_listed_for_review` (`catalog_tool review-selftest`, no generation run)
**Target Platform**: all three; Qt-free
**Project Type**: command-line check program
**Performance Goals**: none; no new measurement
**Constraints**: no generator source, hash or limit changes
**Scale/Scope**: 1 constant, 1 report section, 1 self-test

## Constitution Check

*GATE: passed before research and again after design.*

- Evidence: the list says what was measured (note data), not how it sounds; the report's own statement on that stays.
- Bounds: the near-duplicate limit stays 0.20. No violation to justify.

## Project Structure

```text
include/midigenesis/generators/semantic_diversity.h   kReviewDistance
tests/tools/catalog_tool.cpp                          review pairs, report section, review-selftest
tests/catalog/CMakeLists.txt                          CTest entry
```

**Structure Decision**: the selection is a small function of its own, so that the self-test needs no catalog run.

## Complexity Tracking

None.
