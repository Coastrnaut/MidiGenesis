# Implementation Plan: Shortlist near-duplicate filter per-class keep and drop rates

**Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1232-mg-1232-shortlist-near-duplicate-filter-per-class-keep-and-drop-rate`) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1232-mg-1232-shortlist-near-duplicate-filter-per-class-keep-and-drop-rate/spec.md`

## Summary

Move the lab's shortlist near-duplicate decision into one public routine (`shortlistAdmits`) in the Qt-free discovery
lab, call it from `runLabCycle` (same decisions, so committed cycles are unchanged), and add `lab_tool
shortlist-classes [--threshold X]`, which builds the planted set (anchor, +12, -12, +5, inversion, retrograde), runs the
routine in rank order without the size cap and prints per-class kept/dropped counts and rates, per-member decisions and
the AC-2 verdict lines. Two CTest entries: `catalog.lab_shortlist_classes` (product threshold) and
`catalog.lab_shortlist_classes_planted` (threshold 1.01, must exit 1 with the inversion failure).

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free)

**Primary Dependencies**: MG-253 semantic descriptor and distance (`semantic_diversity.h`), MG-255 discovery lab

**Storage**: none (planted set built in the test tool)

**Testing**: CTest `catalog.lab_shortlist_classes`, `catalog.lab_shortlist_classes_planted`; `catalog.discovery_lab` unchanged and still passing

**Target Platform**: Windows x64 of record; Linux and macOS CI (core tests in every preset)

**Project Type**: library routine plus test tool command

**Performance Goals**: under 1 s (six descriptors)

**Constraints**: Qt-free core; no change to committed cycle reports; deterministic output

**Scale/Scope**: one routine, one tool command, two CTest entries

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20, CMake, CTest |
| II Offline deterministic core | PASS | Qt-free, no I/O in the routine, fixed planted notes |
| IV Verified MIDI correctness | PASS | planted notes validated by the lab's own span check |
| V Test-first evidence | PASS | planted defect (drop-everything threshold) must fail |
| VI Honest claims | PASS | filter misses are stated, not hidden; measurement, not quality |

## Project Structure

```text
specs/1232-.../ plan.md, research.md, data-model.md, quickstart.md, contracts/shortlist-classes.md, tasks.md
include/midigenesis/generators/discovery_lab.h   # shortlistAdmits declaration
src/generators/discovery_lab.cpp                 # routine; runLabCycle calls it
tests/tools/lab_tool.cpp                         # shortlist-classes command and planted set
tests/catalog/CMakeLists.txt                     # two CTest entries
```

**Structure Decision**: the planted set lives in the existing lab test tool (one file), the decision in the product lab.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/shortlist-classes.md](contracts/shortlist-classes.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
