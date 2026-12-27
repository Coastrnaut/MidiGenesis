# Implementation Plan: A reproduction that compared nothing is never "reproduced" (MG-3925)

**Branch**: `feat/reproduce-and-studio-effort` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The reproduce report's outcome becomes `nothing_compared` when 0 entries were compared and no difference was found.
The report then carries `outcome_reason`, and the exit code is the validation exit, with or without `--track`. The
record schema names the new value.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free), CMake presets, MSVC.
**Testing**: `evidence.run_all_reproduce_nothing_compared` (mg_core_tests run_all_skips nothing) on a planted pipeline
root (tests/r6/hb); `evidence.run_all_skipped_counts_reported` keeps the one-entry reproduced case (RSK-046/047).
**Constraints**: no registered entry of the repository is run; no committed file changes.

## Constitution Check

- Evidence integrity: a reproduction never claims success without a comparison. PASS
- Qt-free tools: mg_evidence is unchanged in its dependencies. PASS

## Files

| File | Change |
|------|--------|
| tools/evidence/reproduce.cpp | outcome `nothing_compared` and `outcome_reason` when 0 entries were compared; exit not 0 also with `--track` |
| tools/evidence/record-schemas.json | evidence-reproduce.schema.json: the new outcome value and `outcome_reason` |
| tests/evidence/run_all_skips/run_all_skips.cpp, tests/r6/experiments.cmake | mode `nothing`, test `evidence.run_all_reproduce_nothing_compared` |

## Project Structure

plan.md, research.md, data-model.md, contracts/reproduce-outcome.md, quickstart.md, tasks.md.
