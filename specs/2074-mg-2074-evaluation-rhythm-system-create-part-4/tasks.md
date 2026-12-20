# Tasks: Accent alignment with the bar's real beat grouping (MG-2074)

**Input**: Design documents from `specs/2074-mg-2074-evaluation-rhythm-system-create-part-4/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/accent-alignment-v2.md

**Tests**: requested by the spec (planted 3+3+2 case, identity test).

## Phase 1: Setup

- [ ] T001 Confirm the identity baseline tests/analysis/expected/metrics_identity_w1.tsv is recorded at the base revision

## Phase 2: Foundational

- [ ] T002 Declare `barGroupStarts(const Composition&, int bar)` in src/analysis/metric_research.h (group starts in ticks; declared `analysis.grouping` "<int>+<int>[+<int>...]" when its sum equals the bar numerator, else the default grouping)

## Phase 3: User Story 1 - Strong positions follow the grouping (P1)

- [ ] T003 [US1] Implement `barGroupStarts` and `rhythm.accent_alignment_v2` (all notes; strong = exact group start; raw = clamp01(0.5 + (mean strong velocity - mean weak velocity) / 64); unknown with fewer than four onsets or no onset on one side) appended after `harmony.chromaticism_weighted` in src/analysis/metric_versioned.cpp
- [ ] T004 [US1] Add the relation row copied from `rhythm.accent_alignment` (mg287_tempo becomes tick; the formula-level velocity direction stays) in src/analysis/metric_relations_data.cpp
- [ ] T005 [US1] Add case `accent_grouping` (8/8 declared 3+3+2: strong eighths 1, 4, 7; v2 > 0.5; old value unchanged; 4/4 v2 == old; malformed grouping ignored) to tests/analysis/research_metrics_check.cpp; register `backlog.cap_0477d.ac01_accent_metric_real_bar_grouping` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - Nothing already measured moves (P1)

- [ ] T006 [US2] Run `core.metrics_identity_w1` and `cli.chart_bytes_mg3527`; 0 changed old rows

## Phase 5: Polish

- [ ] T007 Include the new id in the metric count update of README.md and docs/guides/engines.md

## Dependencies

T001 first; T002 before T003; T003 before T004-T005; T006-T007 last. Shares src/analysis/metric_versioned.cpp with MG-2063.

## Parallel Example

T004 and T005 touch different files after T003.

## Implementation Strategy

Single story MVP: US1 + US2.
