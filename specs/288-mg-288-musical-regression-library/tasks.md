# Tasks: MG-288 Musical regression library

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/regression-tool.md](contracts/regression-tool.md)

**Tests**: test-first (constitution V): CTest entries and the red build come before the tool exists.

## Phase 1: Setup

- [X] T001 Register `regression_tool` (mg_core only) and CTest entries `core.regression_library`, `core.regression_selftest`, `core.regression_repin_no_reason` (WILL_FAIL), `core.regression_repin_new`, `core.regression_repin_exists` (WILL_FAIL, requires the previous) in an appended block of tests/CMakeLists.txt (FR-007, FR-008, FR-010, FR-011)
- [X] T002 Record the red build (target source missing) in .autonomy/evidence/MG-288/red-phase-build.log (constitution V)

## Phase 2: Foundational

- [X] T003 Create tests/support/regression_library.h skeleton: `RegressionCase`, `Contrast`, `ExceptionCheck`, `EngineCase` per data-model.md; helpers reuse `fxBase`/`fxTrack`/`fxNote` from tests/support/metric_reference_fixtures.h (FR-001, FR-004)
- [X] T004 Implement pin-file read/write in tests/tools/regression_tool.cpp: header `# mg.regression pins version=N`, `# reason:`, `# date:`, `# tolerance: 1e-9`; body `case=<name> field=<field> value=<value>`; highest N wins; malformed line = error naming the line (FR-007, Edge Cases)

## Phase 3: User Story 1 - Metric sensitivity (P1)

**Independent test**: `regression_tool report .` lists each contrast with measured margins; all PASS.

- [X] T005 [US1] Hand-build cases in tests/support/regression_library.h: good reference (fxCMajorSong), over-repetition, incoherent, empty-tracks, all-silent, smooth and awkward voice-leading, quantized and ragged timing (FR-001, FR-002)
- [X] T006 [US1] Define at least 12 contrasts (metric, direction, margin, reason) across the six categories in tests/support/regression_library.h (FR-003, SC-001)
- [X] T007 [US1] Evaluate contrasts in tests/tools/regression_tool.cpp with `CONTRAST <name> PASS|FAIL low= high= margin= min=` output; unknown on either side fails (FR-003)

## Phase 4: User Story 2 - Intentional exceptions (P1)

**Independent test**: three EXCEPTION lines PASS with declared/undeclared outcomes.

- [X] T008 [US2] Planned-ninths case: chord-tone duration with `analysis.tensions=2` equals 1.0 (every note is a chord tone or the declared ninth) and exceeds the undeclared value (FR-005)
- [X] T009 [US2] Power-chord riff: `interpretMetric` of voice.parallel_perfect_rate is Above under common_practice and Within under electronic (FR-005)
- [X] T010 [US2] Swing case: with `analysis.swing` declared the swing-aware rhythm descriptors equal the straight version; undeclared at least one differs (FR-005, SC-002)

## Phase 5: User Story 3 - Engine pins (P2)

**Independent test**: check reports zero mismatches; round-1 references match docs/benchmarks/round1-baseline.json.

- [X] T011 [US3] Round-1 references (progressive_trance/2026, ambient/7, jazz/99): hash and notes-by-role compared with docs/benchmarks/round1-baseline.json; missing file/entry = failure (FR-006, FR-009)
- [X] T012 [US3] MGL compile of tests/fixtures/mgl/compile/reference.mgl seed 7, round-2 strategy fingerprints, six mutations, one crossover and a small evolve run pinned in tests/tools/regression_tool.cpp (FR-006)
- [X] T013 [US3] Export round trip for every hand-built case (re-imported MIDI byte-identical) pinned as `roundtrip_notes=1` and `reexport_stable=1` (also enforced independently of pins) (FR-006, constitution IV)
- [X] T014 [US3] Write tests/fixtures/regression/library_v1.txt with `repin` (reason "initial pin (MG-288)") and confirm check passes in Debug and Release (FR-004, SC-005)

## Phase 6: User Story 4 - Versioned re-pin and detection (P2)

**Independent test**: negative CTests fail as required; selftest detects every perturbation.

- [X] T015 [US4] `repin` refuses empty reason (exit 2) and existing target (exit 3); `--out-dir` writes outside the repo for tests (FR-008)
- [X] T016 [US4] `selftest`: moved note, metric pin off by 1e-6, changed engine seed, dropped case, tampered pin copy in scratch dir each detected (FR-011, SC-004)

## Phase 7: Polish

- [X] T017 [P] Document categories, contrasts, exceptions, tolerance and the re-pin procedure in docs/guides/regression-library.md
- [X] T018 [P] Record the MG-288 sources and original-material note in docs/research/round2-musical-intelligence.md
- [X] T019 Run the native gate (Debug, Release, core-only) and commit evidence under .autonomy/evidence/MG-288/

## Dependencies

T001-T002 → T003-T004 → US1 (T005-T007) → US2 (T008-T010) → US3 (T011-T014) → US4 (T015-T016) → T017-T019.
US1 and US2 share the case header; US3 needs the pin format (T004). T017 and T018 are parallel.

## Implementation strategy

MVP = US1 (contrasts). Then exceptions, engine pins with v1 pins, negative paths, docs, gate.
