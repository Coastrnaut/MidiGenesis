# Implementation Plan: Metre and key in the variation operators

**Branch**: `feat/b1000-evidence-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

The operators ask two small questions, "which beat does this bar have" and "which key holds here", instead of assuming quarter notes and the first key.

## Technical Context

**Language/Version**: C++20, Qt-free core | **Primary Dependencies**: `core` (time map, key changes), `theory`
**Testing**: new `test_mutation_meter_key`; existing `test_mutation_catalog` | **Target Platform**: Windows, Linux, macOS
**Constraints**: same notes as before in x/4 songs with one key; same order of random draws; no regular expressions

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CMake only |
| II Local-first, offline, deterministic | Pass: no connection, same input gives same output |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted cases first; written, run deferred to the final test run |
| VI Honest quality claims | Pass: the operators make no claim about quality |
| VII Provenance, privacy, licence | Pass: no recorded file is changed |

Post-design re-check: unchanged (pass).

## Design

1. `keyAt(song, tick)`, private to the catalog file: the last key change at or before the tick's bar, else the song's key.
2. `beatTicks(song, bar)`: the note value below the line, three of them in 6/8, 9/8 and 12/8.
3. `onBeat(tick)`: the distance from the start of the bar is a multiple of `beatTicks`.
4. Accent, ghost and syncopate use 2 and 3; swing keeps its quarter grid, counted from the bar start, and skips bars with an
   eighth or shorter below the line.
5. Each scale and chord operator asks `keyAt` at the place it writes to. "Needs a scale" and "needs seven steps" must
   hold for every key in the region.
6. The changed operators get version 2 in the catalog table.

## Project Structure

```text
src/evolution/mutation_catalog.cpp                  # keyAt, beatTicks and the operators
docs/lab/reference/evolution/mutation-catalog.md    # the rule; two limits removed
tests/unit/test_mutation_meter_key.cpp              # new test, found by the file pattern of the unit tests
tests/unit/test_mutation_catalog.cpp                # expected versions, per id
tests/test-audit.tsv                                # + one row
```

**Structure Decision**: no contracts/ and no data-model.md: no command, file format or operator name changes.

## Complexity Tracking

None.
