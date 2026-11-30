# Tasks: MG-258 Pitch statistics

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Add `dump <fixture>` to tests/tools/metric_tool.cpp (notes per track with role, sections with start_tick/end_tick, chords, key, extended metric values) and register CTest `oracle.metric_families` in tests/CMakeLists.txt (Python block)

## Phase 2: Foundational

- [X] T002 Declare `registerHistogramDistance` in include/midigenesis/analysis/metric_registry.h and the family hooks `pitchSpecs()` / `computePitchMetrics()` plus shared helpers (isPitched, skylineLine, entropyBits, conditionalEntropyBits, jensenShannonBits) in src/analysis/metric_families.h

## Phase 3: User Story 1 - Whole-texture pitch descriptors (P1)

**Independent test**: analytic line fixture equals hand arithmetic; bass changes texture range but not melody range.

- [X] T003 [US1] Write failing tests `registeredAndDocumented`, `analyticLineFixture`, `distinctFromBaseline` in tests/unit/test_metric_pitch.cpp
- [X] T004 [US1] Write the independent oracle for the pitch family in tests/oracles/metric_family_oracle.py
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-258/red-phase-build.log
- [X] T006 [US1] Implement specs and computation of range_semitones ("min(1, raw / 60)"), class_entropy_weighted ("raw / log2(12)"), class_transition_entropy, unique_count ("min(1, raw / 48)"), repeated_ratio in src/analysis/metric_pitch.cpp; append to the registry and computeExtendedMetrics in src/analysis/metric_registry.cpp

## Phase 4: User Story 2 - Register comparison (P1)

**Independent test**: JSD 0.3112781 on the two-section fixture; 1 for disjoint, 0 for identical registers.

- [X] T007 [US2] Write failing test `registerShiftJsd` in tests/unit/test_metric_pitch.cpp
- [X] T008 [US2] Implement register_shift_jsd (unknown when "fewer than two sections containing pitched notes") and `registerHistogramDistance` in src/analysis/metric_pitch.cpp

## Phase 5: User Story 3 - Transposition and unknown (P2)

- [X] T009 [US3] Write failing tests `transpositionInvariance`, `unknownHandling` in tests/unit/test_metric_pitch.cpp
- [X] T010 [US3] Ensure unknown values carry value 0, confidence 0 and an "unknown:" explanation (src/analysis/metric_registry.cpp `detail::unknownValue`)

## Phase 6: Polish

- [X] T011 Regenerate docs/metrics/metric-catalog.md and docs/metrics/metric-registry.json; add a pitch-family section (non-redundancy rationale) to docs/metrics/baseline-audit.md; update tests/unit/test_metric_registry.cpp expectations only where the count is asserted (baseline assertions unchanged)
- [X] T012 Run full native gates (Debug/Release, core preset) into .autonomy/evidence/MG-258/ and confirm core.metric_baseline shows 0 differences
- [X] T013 Commit `feat(mg-258): ...` without attribution trailers

## Dependencies

T001-T002 → US1 (T003-T006) → US2 (T007-T008) → US3 (T009-T010) → T011-T013. Tests T003/T007/T009 are written together before the red build T005.

## Parallel opportunities

T004 (Python oracle) alongside T003; T007/T009 in the same file, so sequential.

## Implementation strategy

MVP = US1 five descriptors with oracle; then register comparison; then invariance/unknown hardening.
