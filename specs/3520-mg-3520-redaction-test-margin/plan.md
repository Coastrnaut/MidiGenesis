# Implementation Plan: Long redaction test has enough time on shared CI machines

**Branch**: `feat/mg-3518-3520-scoring-redaction` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Measure core.redaction_long_input on the three CI systems from their logs (done: spec "Measurement record"), confirm the
600 s limit is at least twice each longest time (it is more than 800 times), and add a one-line comment at the test's
registration in tests/orchestration/CMakeLists.txt naming this record. The test source and its inputs are unchanged.

## Technical Context

**Language/Version**: CMake (comment only); C++ test source untouched
**Primary Dependencies**: GitHub Actions logs read with `gh` (read only)
**Testing**: core.redaction_long_input itself (runs unchanged); configure re-run after the CMake comment
**Constraints**: no input size change (AC-2); no limit change needed
**Scale/Scope**: one comment line, one spec record

## Constitution Check

- V (proportionate, honest verification): the margin is measured from real CI runs, not assumed. Pass.
- No product code, Qt-free core untouched. Pass.

## Project Structure

```text
specs/3520-mg-3520-redaction-test-margin/ (spec.md with the record, plan.md, research.md, quickstart.md, tasks.md)
tests/orchestration/CMakeLists.txt        comment at core.redaction_long_input
```

## Complexity Tracking

None.
