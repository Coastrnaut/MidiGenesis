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
| VII Provenance, privacy, licence | Pass: no recorded file is changed; old checkpoints are refused, not rewritten |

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
7. `kMutationCatalogVersion` becomes `mg.mutations.v2`. `evolve.refine_keep` takes it as `operators_version`, checks it and so
   stores it in the replay request. Refusal `mcp.evolve.operators_version`. The field is not marked required in the schema,
   because the schema check would then refuse a request without it with a message that explains nothing.
8. The staged checkpoint gets `operatorsVersion` inside its integrity hash. Run and resume refuse another value or none with
   `campaign.operators_version`; loading and exporting finished songs do not. A checkpoint without the field keeps the hash it
   was written with.
9. `test_mutation_recorded_songs` holds ten note hashes. They are recorded at `c1d3f0447`, the commit before the operators
   changed, with the command in its file header. The file uses nothing that commit does not have.

## Project Structure

```text
src/evolution/mutation_catalog.cpp                  # keyAt, beatTicks and the operators
docs/lab/reference/evolution/mutation-catalog.md    # the rule; two limits removed
tests/unit/test_mutation_meter_key.cpp              # new test, found by the file pattern of the unit tests
tests/unit/test_mutation_catalog.cpp                # expected versions, per id
tests/unit/test_mutation_recorded_songs.cpp         # ten hashes from the code before this feature
src/mcp/tools/evolution_tools.cpp                   # operators_version of evolve.refine_keep
src/evolution/staged_campaign.cpp                   # operatorsVersion of the checkpoint
tests/test-audit.tsv                                # + one row
```

**Structure Decision**: no data-model.md. The two new fields and their refusals are in points 7 and 8 above.

## Complexity Tracking

None.
