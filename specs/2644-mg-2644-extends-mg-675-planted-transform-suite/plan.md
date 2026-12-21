# Implementation Plan: Error rates of the motif detectors on planted songs

**Branch**: `feat/g-build-prov` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

One new analysis source counts what the two detectors find in planted, untouched and wrong-passage cases and writes a report
with score intervals; it takes a detector as a function, so a planted "always" or "never" detector can be measured the same
way. A second function compares a label with the events of both songs. A third judges a finding from the notes alone.
`reorderSections` moves tempo and metre statements with their sections. A test program makes the report from the 24 songs and
compares it with the one in the repository.

## Technical Context

**Language/Version**: C++20 in `mg_core` (no Qt)

**Primary Dependencies**: none new; the score interval of `experiment_stats.h`

**Storage**: `tests/r6/transforms/detector-rates.json` (generated, about 30 KB)

**Testing**: CTest `backlog.r8_371.ac01` to `ac04`, plus the existing suites of MG-675, 680, 681, 687 and 707

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: library function and test program

**Performance Goals**: the report in under 3 minutes in a Release build

**Constraints**: same bytes on each run; no stored label, fault or relation file changes

**Scale/Scope**: 672 cases, 2 detectors, 3 searches per case

## Constitution Check

- Qt-free core, offline, deterministic: yes.
- Honest evidence: rates come with intervals, per-song counts and a list of what they do not show; no claim about music by
  people. Pass.
- Full Spec Kit folder; the passed feature MG-675 stays as it is. Pass.

Checked again after the design: no violation.

## Project Structure

```text
include/midigenesis/analysis/planted_rates.h      detectors as functions, label check, finding check, report
src/analysis/planted_rates.cpp
src/analysis/metamorphic_relations.cpp            section reorder moves tempo and metre
tests/r6/transforms/planted_rates_check.cpp       ac01..ac04
tests/r6/transforms/detector-rates.json           the report
tests/r6/transforms/README.md                     how to read and regenerate it
```

**Structure Decision**: counting is a library function because a test must be able to give it a planted detector; making the
report stays in the test program, as with the labels.

## Complexity Tracking

None.
