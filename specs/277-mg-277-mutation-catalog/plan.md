# Implementation Plan: MG-277 Mutation catalog

**Branch**: `worktree-agent-aa0a7f043a17cf4b0` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a versioned catalog of 66 named mutation operators (motif 19, rhythm 15, harmony 11, arrangement 7,
expression 14) in a new Qt-free evolution unit: `include/midigenesis/evolution/mutation_catalog.h` and
`src/evolution/mutation_catalog.cpp`. `applyMutation(c, opId, target, rng)` resolves the target (track, bar
region), collects editable notes / chords (track, note, chord and section locks honoured), runs the operator on
a working copy, validates the result and commits it only on success, returning a report of exactly what
changed. The round-1 `Mutation` enum, `mutate`, `crossover` and `evolve` are untouched, so every historical
evolution and campaign fixture is preserved. Count before: 6; after: 6 round-1 + 66 catalog.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (`score.h`, `validate.h`, `random.h`, `theory.h`: `findScale`, `degreeOf`, `degreeToPitch`, `snapToScale`, `inScale`, `makeChord`, `chordQualities`, `romanToChord`, `substitute`, `instruments`, `defaultInstrumentFor`, `keyPrefersFlats`)

**Storage**: none

**Testing**: new QtTest `test_mutation_catalog` (generic per-operator harness + per-operator postcondition oracles written independently in the test); `test_evolution`, `test_campaign` unchanged; core standalone check gains a catalog smoke assertion so the Qt-free preset exercises it.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: every operator O(n log n) on the target track; full test harness (66 ops x several seeds x lock scenarios) a few seconds in Debug

**Constraints**: deterministic per seed (all draws via `RandomStream`); transactional (copy, validate, commit); max 20 000 notes per track after mutation; no Qt, no network

**Scale/Scope**: 66 operators, 1 new header, 1 new source, 1 new test, small core-standalone addition

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: seeded `RandomStream`, no clocks, no Qt |
| III Modular engines | Pass: evolution depends on core/theory only; generators not touched |
| IV MIDI correctness / locks | Pass: locks fail closed (`mutation.locked`), result validated before commit |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-277/red-phase-build.log` before implementation |
| VI Honest quality | Pass: operators are moves, no quality claim |
| VII Provenance | Pass: own implementation of textbook transformations; sources S049/S050 (register) for evolutionary operators in music |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/mutation_catalog.h  # new: MutationFamily, touches mask, MutationOpInfo, MutationTarget, MutationReport, catalog, applyMutation, resolveMutationRegion
src/evolution/mutation_catalog.cpp                # new: 66 operators + shared target/lock/validation machinery
tests/unit/test_mutation_catalog.cpp              # new: count/coverage, seed, postconditions, full/partial locks, typed errors, round-1 unchanged
tests/core_standalone/main.cpp                    # + catalog size and one Qt-free application
docs/evolution/mutation-catalog.md                # new: operator table (id, family, changes, preserves)
```

Source files are globbed per module (`src/CMakeLists.txt`), tests per directory; no CMake edits needed.

## Design

1. `resolveMutationRegion(c, target)` -> [a, b) or `mutation.bad_target` (clarification 1).
2. Candidate tracks / editable notes per clarification 2 and 4; harmony operators use editable chords.
3. Each operator is a function `(Ctx&) -> Status` on a working copy. `Ctx` gives the region, the track, the
   indices of editable notes in onset order, the scale, the allowed pitch range, the rng and report helpers
   (`changed`, `added`, `removed`).
4. After the operator: re-sort the track, check the size bound, run `validateComposition` (errors ->
   `mutation.invalid_result`, defensive; should never happen) and a defensive lock audit (locked notes, chords,
   locked tracks, locked-section content identical); then commit and return the report.
5. Postcondition tests compare before/after per note identity and per chord index using the declared
   `touches` mask (generic) and an operator-specific oracle (independent formulas in the test).

## Complexity Tracking

None.
