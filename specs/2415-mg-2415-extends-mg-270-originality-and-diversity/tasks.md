# Tasks: MG-2415 Batch diversity compared with the reference set's own diversity

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reference-comparison.md

**Feature regex**: `^backlog\.r8_142\.(ac01|ac01_planted|unchanged)$`

**Regression regex**: `^(core\.diversity_descriptor_rule|core\.r6_all_voices_fingerprint|core\.r6_simrepr_deterministic|test_diversity)$`

**Planted fault** (`backlog.r8_142.ac01_planted`, PASS `diversity_reference_check planted: OK [(]reverted report rejected[)]`): the checker of mode `ac01` run on the fixture report with `referenceComparison` reset to its default (MG-270 at its passed state) must fail.

**Split**: none (about 1.5 h). No GUI part.

## Phase 1: Setup

- [x] T001 Register `backlog.r8_142.ac01`, `backlog.r8_142.ac01_planted` and `backlog.r8_142.unchanged` after `core.diversity_descriptor_rule` (line 161) in `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests diversity_reference_check core_standalone/diversity_reference_check.cpp)`, link `mg_core`, `mg_apply_flags`, modes `ac01`, `planted`, `unchanged`, PASS `diversity_reference_check <mode>: OK`

## Phase 2: Foundational

- [x] T002 Add `struct ReferenceComparison` with the fields and known flags of data-model.md and the member `referenceComparison` to `BatchDiversityReport` in `include/midigenesis/analysis/diversity.h`, with a comment naming MG-2415 (Qt-free)

## Phase 3: User Story 1 - batch versus reference (P1)

**Independent test**: `ctest -R "^backlog\.r8_142\."`

- [x] T003 [US1] After the coverage block (line 189) of `analyzeBatchDiversity` in `src/analysis/diversity.cpp`, compute from the existing `refs` and `fp`: reference duplicates (given order, `duplicateThreshold`; "known with >= 2 fingerprinted references"), reference mean and minimum nearest distance ("known with >= 2"), batch and reference mean pairwise distance (unordered pairs, "known with >= 1 pair"), between-set mean ("known with >= 1 of each"), and the three deltas batch minus reference ("known only when both sides are known"); write only `rep.referenceComparison`
- [x] T004 [US1] Write mode `ac01` of `tests/core_standalone/diversity_reference_check.cpp`: four batch songs (two near copies) and four distinct references with provenance `original`, built from original synthetic lines in the check; assert batch duplicate rate 0.25, reference 0, `duplicateRateDelta` +0.25, `meanNearestDelta` < 0 equal to the hand-computed value, all to 1e-12; a run with one reference leaves every reference figure and delta unknown
- [x] T005 [US1] Write mode `planted` in the same file: copy the `ac01` report, reset `referenceComparison` to `{}`, run the `ac01` checker on it and require that it fails
- [x] T006 [US1] Write mode `unchanged` in the same file: on lines built like those of `tests/unit/test_diversity.cpp`, every MG-270 field (items, similarity, duplicate rate, nearest, coverage, covered references, disclaimer) equals literal values recorded in the check from a run at the branch base (before T003)

## Phase 4: Polish

- [x] T007 Run the feature and regression regexes through the test token (gate 4c review 2026-12-25: backlog.r8_142.ac01, _ac01_planted, _unchanged and the regression tests core.diversity_descriptor_rule, core.r6_all_voices_fingerprint, core.r6_simrepr_deterministic, test_diversity passed in gate 4c test-product.log)

## Dependencies

T001-T002 first; T003 before T004-T006; T007 last.

## Parallel examples

T004, T005 and T006 are modes of one file: write them one after another.

## Implementation strategy

One increment.
