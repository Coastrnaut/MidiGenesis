# Tasks: MG-265 Texture descriptors

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/
**Tests**: required (test-first; failing build recorded before implementation).

## Phase 1: Setup

- [X] T001 Declare `computeTextureDescriptors(c)` and `textureDensityCurve(c)` in include/midigenesis/analysis/metric_registry.h (FR-001, FR-005)

## Phase 2: Foundational

- [X] T002 Declare `textureSpecs()` and `computeTextureMetrics(c)` in src/analysis/metric_families.h; append the family to `buildRegistry()` and `computeExtendedMetrics()` in src/analysis/metric_registry.cpp (FR-001, FR-002)

## Phase 3: User Story 1 - Texture thickness (P1)

**Independent test**: monophonic 1 / 0 / 1 / 0; polyphonic 3.4 / 1.44 / 1.8 / 0.6; block chords sustained 0 with polyphony 3.

- [X] T003 [US1] Write failing tests `registered`, `emptyFixture`, `monophonicFixture`, `polyphonicFixture`, `blockChordsVsPad` in tests/unit/test_metric_texture.cpp (FR-001..FR-004, SC-001)
- [X] T004 [P] [US1] Add the texture section (own sweep, own beat walk, own density curve) to tests/oracles/metric_family_oracle.py (FR-008)
- [X] T005 [US1] Record the failing build to .autonomy/evidence/MG-265/red-phase-build.log
- [X] T006 [US1] Implement specs and the exact pitched sweep ("distinct sounding pitches", "pitch div 12" bands, time-weighted over active time) and sustained overlap ("start < t < end" over distinct pitched onset ticks) in src/analysis/metric_texture.cpp (FR-009)

## Phase 4: User Story 2 - Silence, layering, density arc (P1)

**Independent test**: polyphonic empty beats 4/9, active-track variance 8/9, density arc -0.6099942813304187; arch +0.8859053438189312 vs valley -0.7634762363846711.

- [X] T007 [US2] Write failing tests `silenceAndLayering`, `densityArcAndCurve` in tests/unit/test_metric_texture.cpp (FR-004, FR-005)
- [X] T008 [US2] Implement the beat walk ("at most 65,536 beats", beat = ticksPerBeat, beats with start < last note end), active track variance, density curve (onsets per quarter note, bars 0..last onset bar) and arch Pearson in src/analysis/metric_texture.cpp

## Phase 5: User Story 3 - No assumption higher better (P1)

- [X] T009 [US3] Write failing test `neutralDescriptorsAndStyles` (all kind descriptor; no "better" in direction; 12 style rows; some value within one style and outside another) in tests/unit/test_metric_texture.cpp (FR-003, FR-006, SC-002)
- [X] T010 [US3] Add 12 uncalibrated style rows (common_practice, pop_rock, electronic x polyphony_mean, empty_beat_rate, sustained_overlap, active_track_variance) in src/analysis/metric_style.cpp

## Phase 6: User Story 4 - Non-redundancy (P2)

- [X] T011 [US4] Write test `distinctFromBaseline` (off-beat staccato: arrangement.polyphony 0 vs polyphony mean 1; three-octave sweep: range 36 vs occupancy 1; layered vs throughout: density_balance equal, active variance differs; arch vs valley order of the same bars with one section per bar: section_contrast equal, arc opposite sign) in tests/unit/test_metric_texture.cpp (FR-007)

## Phase 7: Polish

- [X] T012 Regenerate docs/metrics/metric-catalog.md and metric-registry.json (`metric_tool write-docs docs/metrics`); add the texture section, non-redundancy table and style table to docs/metrics/round2-families.md
- [X] T013 Run native gates (Debug, Release, core-only) incl. core.metric_baseline, benchmark.round1_baseline, oracle.metric_families; save logs under .autonomy/evidence/MG-265/ (FR-008, SC-003, SC-004)
- [X] T014 Commit `feat(mg-265): ...` without attribution trailers

## Dependencies

T001-T002 → US1 → US2 → US3 → US4 → polish; test tasks T003/T007/T009 written before T005 (red build).

## Parallel opportunities

T004 alongside T003.

## Implementation strategy

MVP = US1 thickness descriptors; then silence/layering/arc; then style interpretation; then non-redundancy evidence.

## Phase 8: Convergence

- [X] T015 Add test `edgeCasesPitchAndMeter` (pitch 130 note ignored by pitch-based descriptors; 3/4 bar density = onsets / 3 quarter notes) in tests/unit/test_metric_texture.cpp per Spec Edge Cases (partial)
- [X] T016 Add test `longInputBeatCap` (one note lasting 70,000 beats: 65,536 beats considered, empty beat rate 0, confidence 1, computed in under one second) in tests/unit/test_metric_texture.cpp per SC-005 (partial)
