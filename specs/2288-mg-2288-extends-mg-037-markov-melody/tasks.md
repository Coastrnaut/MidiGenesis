# Tasks: Compare a motif under the baseline and the project Markov model (MG-2288)

**Input**: spec.md, plan.md, data-model.md, contracts/analyze-markov-compare.md
**Feature CTest regex**: `^backlog\.r8_015\.ac01$`; targeted with `^cli\.analyze` (including the new
`cli.analyze_markov_compare`) and `^core\.melody\.`
**Planted faults** (each must turn a test red):
- PF-1: project model trained with the motif's own notes -> the leap motif's project score inflates and the stepwise
  motif's `closer_to` flips; ac01 fails on the stated outcome.
- PF-2: different smoothing vocabularies per model -> ac01's exact expected means (computed in the test from the
  formula) differ.
- PF-3: first interval dropped instead of scored by the unigram -> ac01's interval count and means differ.
- PF-4: MG-037 behaviour (no comparison) -> ac01 and cli.analyze_markov_compare fail.

## Phase 1: Setup

- [X] T001 Register tests/core_standalone/mg2288_markov_compare_check.cpp in tests/generators/CMakeLists.txt after the `core.melody.*` tests (~line 597): `mg_test_program(mg_core_tests mg2288_markov_compare_check ...)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.r8_015.ac01 ...)` with PASS_REGULAR_EXPRESSION "mg2288_markov_compare_check: OK", TIMEOUT 300. (reader tick00, 2026-12-24: tests/generators/CMakeLists.txt:615-619; backlog.r8_015.ac01 Passed in gate 2)
- [X] T002 (as written 2026-12-23: analyze reads no .mgl and a .mid keeps no motif ids, so the test is a cmake -P script,
  tests/cli/analyze_markov_compare_mg2288.cmake, that compiles the fixture to a project with `mgl compile --project`, runs
  `analyze --markov-compare` on it, reads the block with string(JSON), checks `steps` closer_to baseline and that the block
  is absent without the flag) Add tests/cli/fixtures/mg2288-motifs.mgl (C major, Lead track: motif `steps` of seconds and motif `leaps` of fourths and fifths, the rest of the melody leaps) and `cli.analyze_markov_compare` in tests/cli/CMakeLists.txt beside `cli.analyze` (line 18): `midigenesis analyze --markov-compare <fixture>` with PASS_REGULAR_EXPRESSION `"markovMotifComparison"` and `"closer_to": ?"baseline"` and FAIL_REGULAR_EXPRESSION `"error"` (key order and spacing of the JSON writer are not assumed); the exact per-row values are asserted in ac01, not here. (reader tick00, 2026-12-24: tests/cli/analyze_markov_compare_mg2288.cmake, tests/cli/fixtures/mg2288-motifs.mgl, tests/cli/CMakeLists.txt:132-135; cli.analyze_markov_compare Passed in gate 2)

## Phase 2: Foundational

- [X] T003 [P] Move `markovCorpus()` out of the anonymous namespace in src/generators/catalog.cpp (line 167) as `generators::markovBaselineCorpus()`, declared in include/midigenesis/generators/generators.h (MG-037 block, line ~124); update both callers (line 346); the corpus data is unchanged. (reader tick00, 2026-12-24: include/midigenesis/generators/generators.h:152, src/generators/catalog.cpp:170, :351)
- [X] T004 [P] Add `MarkovScore { double meanLog2; double seenShare; std::size_t intervals; }` and `markovIntervalScore(const MarkovModel&, const std::vector<int>& intervals, const std::set<int>& vocabulary)` in generators.h and src/generators/melody.cpp: first interval by the unigram counts, the rest by the order-1 context, add-one smoothing over `vocabulary`; seen share per FR-004. (reader tick00, 2026-12-24: include/midigenesis/generators/generators.h:157-162, src/generators/melody.cpp:796)

## Phase 3: User Story 1 - how typical is this motif (P1)

- [X] T005 [US1] Write ac01 in tests/core_standalone/mg2288_markov_compare_check.cpp: build the planted song in code; expect two rows in plan order; `steps` closer_to baseline, `leaps` closer_to project; the means equal the formula computed in the test to 6 decimals; a one-note motif gives `no_intervals`; a song without motifs gives one `melody` row with project null "no_motif"; a melody of one interval outside the motif gives "project_too_short" (PF-1..PF-4). (reader tick00, 2026-12-24: tests/core_standalone/mg2288_markov_compare_check.cpp:8-10, :149-164; backlog.r8_015.ac01 Passed in gate 2)
- [X] T006 [US1] Implement `analysis::markovMotifComparison(const Composition&, const Track* melodyTrack)` and `toJson` in include/midigenesis/analysis/markov_compare.h and src/analysis/markov_compare.cpp (new): melody notes from `analysis::melodySource` (analysis.h:73) or the given track (highest pitch on equal starts); motif pitches from notes with `motifId` (score.h:27) in time order, first occurrence, else `MotifDef::degrees` (score.h:100) from the key tonic; project model `trainMarkov(runs, 1)` with provenance "original" on the runs left after removing every note of that motif; shared vocabulary = intervals of both models plus the motif's; fields per data-model.md: "closer_to ("baseline" | "project" | "tie" | null when either side is missing)", "project_reason (null | "no_motif" | "project_too_short")". (reader tick00, 2026-12-24: include/midigenesis/analysis/markov_compare.h, src/analysis/markov_compare.cpp:68)
- [X] T007 [US1] Add `markov-compare` to the analyze flags in src/cli/main.cpp:155 and emit `out["markovMotifComparison"]` in `cmdAnalyze` (main.cpp:927, after `melodyChordFit` ~line 1010) only when set, passing `selected` for `--melody-track`. (reader tick00, 2026-12-24: src/cli/main.cpp:159, :1059-1060)
- [X] T008 [US1] Document `--markov-compare` in docs/cli/README.md (analyze section). (reader tick00, 2026-12-24: docs/cli/README.md:2736)

## Phase 4: Polish

- [X] T009 Run the targeted tests through the test pool; confirm `cli.analyze` and every analyze golden unchanged, the `markov_order1/2` strategy outputs unchanged (their catalogue tests), and no registry row or metric value changed. (reader tick00, 2026-12-24: cli.analyze, cli.analyze_markov_compare, backlog.r8_015.ac01 Passed; gate 2 test-product.log 100% passed)

## Dependencies

T001/T002 -> T003/T004 -> T005/T006 -> T007 -> T008 -> T009.

## Parallel examples

T003 with T004; T005 beside T006.

## Implementation strategy

One story, about 2 h; no split. No research ruling needed.
