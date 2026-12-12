# Implementation Plan: MG-1119 Corpus census input (F43-D5)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end and MG-1113 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Copy `docs/lab/paper/exp/x8-results.md` byte-unchanged to `tests/fixtures/r6_corpus_census/x8-results.md`; record
   its sha256 (`cmake -E sha256sum`).
2. `tests/r6/corpus/corpus_census_check.cpp`: `kX8 = "tests/fixtures/r6_corpus_census/x8-results.md"`, add `kX8Sha256`;
   before CC-002 hash the copy (existing helper in the r6t test library, or `mgh` sha256) and fail CC-002 naming the
   file on mismatch; header comment cites `<base commit>:docs/lab/paper/exp/x8-results.md`.
3. New CC-002b: none of the program's path constants (`kCensusFile`, `kX8`, `kTuningPrompts`) starts with
   `docs/lab/paper/`.
4. New planted case (pattern of `test_planted_evidence_change`): copy the fixture to a temporary dir, change the
   `claude-tools` count 55 -> 56, require `x8PlanCounts` != `kExpected`.

## Technical Context

**Language/Version**: C++20 (`mg_core_tests` program) | **Testing**: `governance.r6_corpus_census` | **Target
Platform**: Windows x64 record; Linux, macOS CI | **Constraints**: no edit under `docs/lab/paper/`; `kExpected` and
the parser unchanged; skip rule unchanged | **Scale/Scope**: about 1 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (C++) | PASS |
| II Offline | PASS |
| V Evidence (planted count change) | PASS |
| VII Provenance (sha256 and commit-path citation) | PASS |

Post-design: PASS.

## Project Structure

```text
tests/fixtures/r6_corpus_census/x8-results.md (new, byte copy)
tests/r6/corpus/corpus_census_check.cpp
```

## Complexity Tracking

None.
