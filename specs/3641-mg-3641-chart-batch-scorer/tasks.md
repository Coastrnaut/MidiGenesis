# Tasks: MG-3641 · Batch candidate scorer with all acceptance guards in one call

**Input**: Design documents from `specs/3641-mg-3641-chart-batch-scorer/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/score-batch.md

**Tests**: requested by the spec (SC-001..SC-005): one CTest, `cli.chart_score_batch`.

## Phase 1: Setup

- [x] T001 Confirm the slot builds `midigenesis` and `mg_evidence` in build/windows-msvc-ninja/Release (agent-ninja-release preset, through the build token)

## Phase 2: Foundational

- [x] T002 Add `score-batch` to the `suggest` option table and the usage text in src/cli/main.cpp, and route `suggest --score-batch` with no positional chart to runSuggest("") (a positional chart with it is refused, exit 5)

## Phase 3: User Story 1 - Score many candidates against one original in one call (P1) MVP

**Goal**: one scorer start writes `mg.suggest.score_batch/1` with per-candidate `suggest`, `analysis` (with `chart_v2`) and `e1`.

**Independent Test**: three dev candidates scored from one start; each row has the parts named in FR-002.

- [x] T003 [US1] Implement readScoreBatch in src/cli/suggest.cpp: schema exactly `mg.suggest.score_batch.input/1`, dialect `funk` or `industrial`, a known weights profile, a lead lane of the dialect, `original` `{source, midi}`, 1..4096 candidates `{id, source, midi}` with non-empty unique ids, each source and midi a path or `{path, sha256}` relative to the batch file, batch file at most 8 MiB, input order kept, any path containing "holdout" (case-insensitive) refused
- [x] T004 [US1] Implement scoreBatchRow in src/cli/suggest.cpp: build the Options a single `suggest` call gets (reference-midi, dialect, weights, lead, source-sha256 and midi-sha256 when given), call suggest(), drop `elapsed_seconds`, add `analysis` = chart::analyzeChart(source, dialect, {weights, lead_lane, original}); a per-row exception gives status `error` with the reason
- [x] T005 [US1] Implement suggestScoreBatch in src/cli/suggest.cpp: refuse any other suggest option, refuse an `--out` equal to an input, score O first (an O failure refuses the run, exit 5, nothing written), then candidates; compute `e1` {term "melody.interval_entropy", candidate, original, delta or "unknown"} from `suggest.chart.known`; write the report with reader, counts and elapsed_seconds; print the `--json` line or a summary
- [x] T006 [US1] Add accept.py batch mode in scripts/experiments/review/accept.py: `--batch`, `--guard-first`; pin every sha256 (each source and midi `{path, sha256}`), run the eight guards per candidate through review_evidence (register_check, harmony_drift, legato_check, length_check, silent_with_receipts with parent = O and chain [O]), call `midigenesis suggest --score-batch` once in a private temporary folder, copy `scores`, `v1_terms`, `chart_v2`, `e1`, write `mg.accept.batch/1` with `scorer_starts`, `probe_starts`, `rules_stamp`, `mode`
- [x] T007 [US1] Write scripts/experiments/review/tests/score_batch_test.py (dev fixture funk-002 and variants in a temporary folder): FR-002 parts present, `scorer_starts` 1, a stale candidate hash gives one `error` row only, invalid batch files refused as a whole
- [x] T008 [US1] Register `cli.chart_score_batch` in tests/cli/CMakeLists.txt beside cli.chart_accept (MG_BIN_DIR environment, timeout 900)

## Phase 4: User Story 2 - Batch results equal the single-candidate results (P1)

**Goal**: byte identity of every batch part with the single commands (AC-2).

**Independent Test**: per dev candidate, canonical JSON equality of the scorer, analysis and guard parts.

- [x] T009 [US2] Extend score_batch_test.py: per candidate compare `suggest` with `midigenesis suggest ... --json` minus `elapsed_seconds`, `analysis` with the `result` of `midigenesis_studio_core studio chart analyze ... --lead-lane L --original O --json`, and the register, harmony_drift, legato, lengths and silent sections with single `accept.py` (final = candidate, parent = original = O)

## Phase 5: User Story 3 - Guard-first screening (P2)

**Goal**: guards run first, refused candidates are not scored, `refused_by` names the first failing guard.

**Independent Test**: a planted register-breaking candidate is refused by RG7 and not scored.

- [x] T010 [US3] Implement the verdict mapping (research R3) and `refused_by` in the fixed order RG7, HD1, pcset30, bass_line, legato, held_ratio, length, silent in scripts/experiments/review/accept.py; with `--guard-first` skip scoring refused candidates (status `refused`, scorer parts null; no scorer start when all are refused)
- [x] T011 [US3] Extend score_batch_test.py: planted lane moved far outside O's register refused by RG7 in guard-first mode and unscored; in score-all mode it is scored and `refused_by` is still RG7; with `--register-report-only` it is not refused

## Phase 6: User Story 4 - Timing on 50 candidates (P2)

- [x] T012 [US4] Extend score_batch_test.py: 50 dev candidates in one `accept.py --batch` run; print count, `scorer_starts`, wall seconds and the projection from 5 single `suggest` runs; assert the batch is faster than the projection

## Phase 7: User Story 5 - Morph50 scored in one scorer start (P2)

- [x] T015 [US5] Let `suggest --score-batch` compile candidates without `midi` with O's credit into `--midi-dir` in src/cli/suggest.cpp and src/cli/main.cpp
- [x] T016 [US5] Add `--batch-score` (batch_morph) and `--emit-edits` (emit) to scripts/experiments/review/morph.py; keep every existing output field
- [x] T017 [US5] Lift the time cap to 900 s for local CLI runs in scripts/experiments/review/morph.py and scripts/experiments/review/chart_review.py (`max_seconds`), 90 s on the MCP path unchanged
- [x] T019 [US5] Add `--emit-charts DIR` (ChartSink: NN.mgchart, NN.mid, hashes in rows) to scripts/experiments/review/morph.py on both paths
- [x] T020 [US5] Default `--seconds` to 90 and report `budget_seconds` in scripts/experiments/review/morph.py
- [x] T021 [US5] Add `match.indices` to the policy matcher in src/generators/performance_edit.cpp (validation, matching, policyEditors text)
- [x] T022 [US2] Decision 146: merge proto/1217 (MG-3640), split accept() into verdict(), give each batch candidate `strict` from verdict() and add the parity assertions to scripts/experiments/review/tests/score_batch_test.py
- [x] T023 [US5] Add `--deep` (200 settings, 300 s) to scripts/experiments/review/morph.py and its test in scripts/experiments/review/tests/morph_score_batch_test.py
- [x] T024 [US2] Decision 181: `category` from the lane counts in scripts/experiments/review/accept.py (verdict and batch rows) with a planted removed-note candidate in scripts/experiments/review/tests/score_batch_test.py
- [x] T025 [US5] Coverage receipt on the morph batch path from chart-morph event changes (scripts/experiments/review/morph.py) and its check against the full review in scripts/experiments/review/tests/morph_score_batch_test.py
- [x] T026 [US2] Witness fields with boundary conventions in scripts/experiments/review/accept.py (verdict and batch rows), RG7 cand_min/cand_max in review_evidence.py, boundary tests in scripts/experiments/review/tests/witness_test.py registered as core.experiment_witness
- [x] T027 [US2] Category from review_evidence.category_181, decision-184 check and header stamp in scripts/experiments/review/accept.py and scripts/experiments/review/tests/score_batch_test.py
- [x] T018 [US5] Write scripts/experiments/review/tests/morph_score_batch_test.py and register `cli.morph_score_batch` in tests/cli/CMakeLists.txt

## Phase 8: Polish

- [x] T013 Build Release and run `cli.chart_score_batch`, `cli.chart_accept`, the CLI suite and `ctest --preset agent-ninja-product` (tests/ changed); record the timing line in the spec folder notes of the report
- [x] T014 Update the accept.py docstring and the review tests' entry-point baseline if the module surface changed (scripts/experiments/review/tests/entry_points.expected.json)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007/T008 → T009 → T010 → T011 → T012 → T013, T014.
US2-US4 extend the same test file and the same script, so they run in sequence after US1.

## Parallel Opportunities

- T006 (Python) can be written while the C++ of T003-T005 builds.
- T014 can be done beside T013.

## Implementation Strategy

MVP is US1 (one scorer start, all parts present). US2 proves identity, US3 adds screening, US4 records timing.

## Phase 9: Convergence

- [x] T028 Reword FR-009 in spec.md so additive report-only fields (category, witness, RG7 cand_min/cand_max) are allowed while verdicts, causes and exit codes stay unchanged per FR-009 (contradicts)
- [x] T029 Restate SC-004 in spec.md: the 50-candidate batch with strict verdicts is timed against single accept.py runs, as scripts/experiments/review/tests/score_batch_test.py does, per SC-004 (contradicts)
- [x] T030 Document `witness` and batch-path `coverage` in contracts/score-batch.md and data-model.md per FR-021/FR-022 (partial)
