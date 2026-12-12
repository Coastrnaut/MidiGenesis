# Implementation Plan: Say what "accepted" means in the benchmark report

**Branch**: `feat/b1000-evidence-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The field keeps its name. The benchmark document and the two field definitions say what it counts, and a docs test keeps the statements there.

## Technical Context

**Language/Version**: CMake script, C++20 comments | **Primary Dependencies**: none
**Testing**: CTest `docs.bench_field_name` | **Target Platform**: Windows x64; Linux and macOS CI
**Constraints**: no field name, report version or recorded file changes

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Local-first, offline, deterministic | Pass: no connection, same input gives same output |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted cases first; written, run deferred to the final test run |
| VI Honest quality claims | Pass: the document no longer lets a count of proposals read as a count of songs |
| VII Provenance, privacy, licence | Pass: no recorded file is changed |

Post-design re-check: unchanged (pass).

## Design

1. Two sentences in the benchmark document, one per meaning.
2. The same explanation as a comment at `TurnRecord::accepted` and `Cell::accepted`.
3. The check reads the document, joins wrapped lines by turning every run of spaces and line ends into one space, and
   looks for each required statement as plain text. With a planted copy that lacks one, it must name the document and the
   missing statement.

## Project Structure

```text
docs/lab/engineering/benchmarks/round2-comparative-tuning.md     # + the statements
include/midigenesis/evolution/comparative_benchmark.h            # comments
tests/docs/bench_field_name/bench_field_name.cmake               # new, the check and its planted copies
tests/repo_check/CMakeLists.txt, tests/governance/dispositions.json, tests/test-audit.tsv   # registration
```

**Structure Decision**: no contracts/ and no data-model.md: nothing public changes.

## Complexity Tracking

None.
