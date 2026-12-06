# Implementation Plan: Explanation consistency across seeds and repeats

**Branch**: `feat/mg-747-804-critique-check` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/749-mg-749-explanation-consistency-across-seeds-and-repeats/spec.md (MG-749, R6-162)

## Summary

A consistency module in mg_core (`include/midigenesis/orchestration/critique_check_consistency.h`,
`src/orchestration/critique_check_consistency.cpp`, namespace `mg::orch`) computes three measures of the independent
critic: repeat identity, the flip-without-local-change rate between two scores of the same plan (a pure slice-level
comparison plus a score-level wrapper over the critic's metric localisation), and the stability of the mock
commentary's statement map across mock seeds. `studio critique consistency` (`src/cli/studio_critique_consistency.cpp`)
compiles the MGL song at each seed and prints the measures.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets (agents: agent-ninja-release)
**Primary Dependencies**: mg_core (analysis/localization.h `localizeMetric`, orchestration/independent_critic.h
`critique`, `defaultCriticMetrics`, orchestration/critique_check_guard.h `checkCritique`, `critiqueFactsFromScore`,
core/random.h, mgl/parser.h + mgl/compiler.h in the CLI); mg_studio_cli (studio_core.h)
**Storage**: none
**Testing**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)"`
**Target Platform**: Windows x64
**Project Type**: core library + CLI
**Performance Goals**: one song at five seeds in well under 60 s Release
**Constraints**: Qt-free core; offline, 0 USD; deterministic canonical JSON (no clock, path or machine data)
**Scale/Scope**: ~300 lines module, ~150 lines CLI, 2 tests

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | MSVC + CMake; new files picked up by the module globs |
| II Offline deterministic | PASS | pure functions of scores; seeded mock wording; no provider |
| III Modular | PASS | measures in mg_core orchestration; the CLI compiles and serialises only |
| IV Locks/approvals | PASS | read-only; nothing is committed |
| V Test-first | PASS | constructed slice pairs (fixtures.json) and both tests before the module |
| VI Honest quality | PASS | flips reported as a property of the typicality design, not a defect; mock labelled `mock` |
| VII Provenance | PASS | seeds, threshold, precision and metric list in the output |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/critique_check_consistency.h   (new)
src/orchestration/critique_check_consistency.cpp                  (new, mg_core)
src/cli/studio_critique_consistency.cpp                           (new: `critique consistency`)
src/cli/studio_core.h, src/cli/studio_commands.cpp                (addCritiqueConsistencyCommand)
tests/r6/critique/consistency/fixtures.json                       (constructed slice pairs with expected counts)
tests/r6/critique/consistency/consistency_check.cpp               (core.r6_critique_consistency)
tests/r6/critique/consistency/r6_critique_consistency.cmake       (cli.r6_critique_consistency)
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt               (registrations)
```

## Design decisions

- **D1 Slice comparison (pure, `compareSlices`)**: inputs are two lists of slices {metric, kind, bar, bars, track,
  known, value, flagged}. A slice key is (metric, kind, bar, bars, track). Unchanged = the key is in both lists, known in
  both, |value_a - value_b| <= precision (0.005). Flip = unchanged and flagged_a != flagged_b. Rate = flips / unchanged
  (null when 0). Counts per metric (sorted by id) and in total.
- **D2 Score comparison (`compareScores`)**: for each critic default metric, `localizeMetric` on both scores at the
  shipped threshold 0.15 (all slice kinds); a slice is flagged when it is in the localisation's flagged list (the
  critic's rule |deviation| >= threshold); then D1. The critic's finding cap is not applied, so every flag counts.
- **D3 Repeat identity**: `critique` twice with the same options; the findings serialised (id, metric, kind, bar, bars,
  track, value, deviation) and the mock statement map at mock seed 1 are compared; the first differing finding index or
  `statement_map` is named.
- **D4 Mock map stability**: the critic's findings rendered under a mock seed: a RandomStream substream
  `critique_consistency.mock` picks for each finding one of two sentence forms ("<metric> is <v> in bars a-b[ on track
  T]." or "In bars a-b[ on track T], <metric> is <v>.") and shuffles the sentence order. The text goes through MG-747
  `checkCritique` against `critiqueFactsFromScore`. The map is the sorted list of (metric, bars, track, label) of the
  statements with a metric. Mock seeds 1..5; reported: maps differing from seed 1's. Label `mock`, cost 0.
- **D5 CLI**: `studio critique consistency --input <song.mgl> [--seeds a,b,...]`; the song text is read from the
  `--input` path, parsed and compiled at each seed (`mgl::CompileOptions.seed`); default seeds 20261203..20261207
  (reversible lead decision: an experiment passes its manifest seeds). Every unordered seed pair is compared in seed
  order. Usage errors `studio.usage.critique_consistency` (2): fewer than two seeds, a seed that is not a non-negative
  integer, duplicate seeds, positional words, no `--input`, an input that is not MGL text. Compile errors keep the
  compiler's codes mapped to the studio parse (4) and validation (5) families (`studio.parse.mgl`,
  `studio.validation.mgl`). Repeat identity and mock stability run on the first seed's score.
- **D6 Output** (`mg.critique.consistency/1`): outcome `measured`, seeds, threshold, precision, metrics,
  repeat_identity {identical, first_difference}, pairs [{seed_a, seed_b, unchanged, flips, rate, per_metric}], totals
  {unchanged, flips, rate}, mock {label, cost_usd, seeds, maps_differing}, note (flips are a property of the typicality
  design), basis.

## Known issues

- Phrase slices whose boundaries differ between seeds have different keys and are never unchanged (by design: the
  place must be the same).
- Analyze round 1 (0 critical, 0 high): U1 (medium) "not MGL text" means an `--input` path whose extension is not
  `.mgl` (case-insensitive): usage error before anything is read; U2 (low) mock seeds are 1..5 (D4); C1 (low) the CLI
  test asserts the mock label too.
