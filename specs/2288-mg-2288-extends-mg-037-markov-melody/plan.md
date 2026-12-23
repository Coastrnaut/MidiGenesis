# Implementation Plan: Compare a motif under the baseline and the project Markov model (MG-2288)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

1. Expose the baseline corpus: `generators::markovBaselineCorpus()` declared in include/midigenesis/generators/generators.h
   (MG-037 block, line ~124) and defined in src/generators/catalog.cpp by moving the existing `markovCorpus()` (line 167,
   inside the anonymous namespace opened at line 98) out of that namespace unchanged; the two `markov_order*` strategies
   (line 346) call it, so their output stays byte-identical.
2. Add `generators::markovIntervalScore(const MarkovModel&, const std::vector<int>& intervals)` in src/generators/melody.cpp
   (beside `trainMarkov`/`sampleMarkov`, line 629-675): mean log2 probability and seen share per spec FR-004 and the
   first-interval clarification, add-one smoothing over a given interval vocabulary.
3. Add `analysis::markovMotifComparison(const Composition&, const Track* melodyTrack)` in src/analysis/markov_compare.cpp
   (new; header include/midigenesis/analysis/markov_compare.h): melody notes from `analysis::melodySource`
   (include/midigenesis/analysis/analysis.h:73) or the given track; motifs from `Composition::motifs` (`MotifDef`,
   include/midigenesis/core/score.h:100) and note `motifId` (score.h:27); trains the project model with `trainMarkov`
   (order 1, provenance "original") on the runs left after removing the motif's notes.
4. CLI: add the `markov-compare` flag to the analyze option table (src/cli/main.cpp:155) and, in `cmdAnalyze`
   (main.cpp:927), add `out["markovMotifComparison"]` after `melodyChordFit` (~line 1010) only when the flag is set.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (generators, analysis), midigenesis CLI | **Storage**: none
| **Testing**: `backlog.r8_015.ac01` (tests/core_standalone/mg2288_markov_compare_check.cpp, registered in
tests/generators/CMakeLists.txt beside the other melody tests); `cli.analyze_markov_compare` in tests/cli/CMakeLists.txt
beside `cli.analyze` (line 18, 125) on tests/cli/fixtures/mg2288-motifs.mgl (new) | **Target Platform**: Windows of record,
Linux, macOS | **Project Type**: CLI + core | **Performance Goals**: none | **Constraints**: default analyze bytes
unchanged; markov strategies byte-identical | **Scale/Scope**: about 2 h

## Constitution Check

Qt-free core PASS; offline, no provider PASS; no registry row, metric value or CHART input PASS; only original or
approved sequences trained (MG-037 FR-003: the song's own melody is "original") PASS.

## Project Structure

```text
include/midigenesis/generators/generators.h, src/generators/catalog.cpp, src/generators/melody.cpp
include/midigenesis/analysis/markov_compare.h (new), src/analysis/markov_compare.cpp (new)
src/cli/main.cpp, docs/cli/README.md (analyze section)
tests/core_standalone/mg2288_markov_compare_check.cpp (new), tests/generators/CMakeLists.txt
tests/cli/fixtures/mg2288-motifs.mgl (new), tests/cli/CMakeLists.txt
```

## Complexity Tracking

None.
