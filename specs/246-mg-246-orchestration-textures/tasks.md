# Tasks: MG-246 Orchestration textures

**Input**: `specs/246-mg-246-orchestration-textures/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-246`) and create `specs/246-mg-246-orchestration-textures/`

## Phase 2: Foundational (tests first)

- [X] T002 Write band oracles in `tests/unit/test_orchestration_textures.cpp`: "band i of B = ranks floor(i P / B) .. floor((i + 1) P / B) - 1" by hand for P {8, 18, 19} x B {2, 3, 4} (FR-001)
- [X] T003 Add contexts (fixture 4/4, E major 3/4, D minor 6/8, 60-72, G major without harmony), generic checks (span, register, diatonic, velocity) and independent role checkers for the six strategies reading band, onset grid, duration and velocity from the notes, 5 seeds x 5 contexts with >= 2 distinct outputs (FR-002..FR-008, SC-001) in `tests/unit/test_orchestration_textures.cpp`
- [X] T004 Add the property matrix vs the other five and `comp_block`, `pad_voice_led`, `vl_spacing_targets`, `cpx_second_species`, `canon_at_octave`, `at_waltz` (FR-010, SC-002) in `tests/unit/test_orchestration_textures.cpp`
- [X] T005 Add registry contracts (category `orchestration`, role Strings, version 1), typed errors (span 11, 1/4 meter, 3 bars sparse, no octave pair, > 8192 steps, unknown id) (FR-009), locked chords read only and baseline (FR-011) in `tests/unit/test_orchestration_textures.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-246/red-phase-build.log` (exit code included)
- [X] T007 Declare the band helpers and strategy entry points in `include/midigenesis/generators/orchestration_textures.h` per contracts/orchestration-textures-api.md

## Phase 3: User Story 1 - Layered register textures (P1)

- [X] T008 [US1] Implement `bandOf`, `bandLow`, `bandHigh`, validation ("span >= 12", "beats per bar >= 2", "<= 8192 half-beat steps") and seeded pick/walk helpers in `src/generators/orchestration_textures.cpp` (FR-001, FR-008, FR-009)
- [X] T009 [US1] Implement `ot_register_partition` (B = 3; bar / beat / half-beat layers, velocities 72 / 80 / 92) and `ot_sparse_to_dense` (B = 4; s(b) = floor(4 b / K); velocities 70 / 78 / 86 / 94; "bars >= 4") in `src/generators/orchestration_textures.cpp` (FR-002, FR-006)

## Phase 4: User Story 2 - Doubling, handoff and antiphony (P1)

- [X] T010 [US2] Implement `ot_octave_doubling` (p and p - 12, velocities 96 / 80; error when no scale pitch in [low + 12, high]), `ot_timbral_handoff` (even bars 96 / h, odd bars 64 / h / 2, shared handoff note, steps <= 2 ranks) and `ot_antiphonal` (g in {1, 2}, choir halves, two distinct pitches per beat) in `src/generators/orchestration_textures.cpp` (FR-003..FR-005)

## Phase 5: User Story 3 - Melody foregrounding (P1)

- [X] T011 [US3] Implement `ot_melody_foreground` (foreground velocity 100 legato, pitches >= s0 + 5; background velocity 60 per beat, highest chord tone else scale pitch in [s0, m - 3]) in `src/generators/orchestration_textures.cpp` (FR-007)

## Phase 6: User Story 4 - Failures, provenance, history (P1)

- [X] T012 [US4] Register the six strategies and append `ot::registerOrchestrationTextureStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `266 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, `README.md` (FR-011)
- [X] T013 [US4] Add the MG-246 entry (existing S060, S061, S048) to `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-011)
- [X] T014 [US4] Verify the `docs/catalog/fixtures.json` diff only adds `ot_*` entries and the count (SC-003)

## Phase 7: Polish and evidence

- [X] T015 Feature check: Debug and Release builds (/W4 /WX), `ctest --preset windows-msvc-release -R` the feature tests plus catalog and baseline, core-only build and `ctest --preset windows-msvc-core-debug -R "core|catalog"`; save output to `.autonomy/evidence/MG-246/feature-check.log`
- [X] T016 Commit `feat(mg-246): ...` with the evidence (no attribution lines)

## Dependencies

Serial T001 -> T016; T002-T006 before T007-T011; T012 after all strategies; T016 after T015.

## Parallel opportunities

T013 (research docs) is independent of T008-T011.

## Implementation strategy

MVP = band helpers and layered textures (US1), then doubling/handoff/antiphony (US2), foreground (US3), integration and gates (US4).

## Phase 8: Convergence

- [X] T017 Assert in `tests/unit/test_orchestration_textures.cpp` that every background note of `ot_melody_foreground` is the highest chord tone (else the highest scale pitch) in [s0, m - 3], m = lowest foreground pitch sounding in its beat, per Spec Clarifications Q5 / US3 (partial)
