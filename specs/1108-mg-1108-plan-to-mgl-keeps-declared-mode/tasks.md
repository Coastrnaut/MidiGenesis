# Tasks: Plan-to-MGL realisation keeps the declared mode (MG-1108)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ambient-swell.md, quickstart.md
**Tests**: requested (FR-005, FR-006); written before the engine change.

## Phase 1: Setup

- [X] T001 Record the before state for P001 seed 2026 (A1, A2: F# share, notes-only key, per-track shares, SMF sha256) in specs/1108-mg-1108-plan-to-mgl-keeps-declared-mode/before.md from the slot's own Release build (offline, `QT_QPA_PLATFORM=offscreen`)

## Phase 2: Foundational

- [X] T002 Add a small no-draw helper in src/generators/math_engines.cpp that returns the swell third interval (4, 3 or none) from the chord sounding at the swell start (major third first, then minor) else the key scale above the swell root (major first, then minor) else none; `Context::scale()` supplies the scale (unknown names fall back to major)

## Phase 3: User Story 1 - minor-key plan through MGL keeps its mode (P1)

**Independent test**: `cli.r6_lab_arm_minor_mode`.

- [X] T003 [US1] Write tests/cli/studio/lab/r6_lab_arm_minor_mode.cmake per contracts/ambient-swell.md (P001 from tuning.json, seed 2026, arms A1 and A2, each twice with `--key-report --json`: exit 0, byte-identical, `declared` and `stored` `D minor`, `notes_only.key` tonic 2 mode `minor`, `pc_histogram[6]` < 0.01; prints `cli.r6_lab_arm_minor_mode: OK`)
- [X] T004 [US1] Register `cli.r6_lab_arm_minor_mode` in tests/cli/CMakeLists.txt beside cli.r6_lab_arm_key_report (same WS/REPO/WORK arguments, PASS_REGULAR_EXPRESSION `cli.r6_lab_arm_minor_mode: OK`, TIMEOUT 900, offscreen Qt environment); reconfigure; run it and record that it fails before T006

## Phase 4: User Story 2 - swell follows chord quality and mode (P1)

**Independent test**: `test_math` slot `ambienceKeepsMode`.

- [X] T005 [US2] Add slot `ambienceKeepsMode` to tests/unit/test_math.cpp: (1) D minor, no chords, 64 bars: no F# note and swell thirds are F; (2) C major, no chords: notes equal the old 0/7/16 rule, computed in the test from the same seed; (3) D minor with a D major chord: swell third F#; (4) a `D5` power chord (pitch classes D and A) in key D `in_sen` (built-in scale {0, 1, 5, 7, 10}, no third above D): swells have root and fifth only; (5) key D `blues` without chords: swell third F (the scale's minor third)
- [X] T006 [US2] Use the T002 helper in the swell loop of `generateAmbience` (src/generators/math_engines.cpp): intervals {0, 7} plus 12 + third when present; keep RNG order, velocities, register checks and note order

## Phase 5: Polish and cross-cutting

- [X] T007 Build through the build token; run `^(test_math|cli\.r6_lab_arm_minor_mode|cli\.r6_lab_arm_key_report)$`, the touched areas (`^(test_generators|test_math|test_mgl.*|cli\.r6_.*lab.*|cli\.r6_studio_lab.*)` and other `mgl`/generator suites present) and `^(governance|docs)\.` through the test token
- [X] T008 For every test that fails on a committed hash or fixture: confirm the change comes from a minor-context swell, regenerate it, and list file, old value, new value and reason under "Regenerated goldens" below (FR-007); list engines with a fixed major third found outside P001's tracks as follow-ups (Clarifications)
- [X] T009 Write the after state into before.md (renamed section "After"), tick tasks, commit `MG-1108 implement: ...`, push

## Regenerated goldens

Reason for every entry: MG-1108 (FB-028), `ambient_texture` version 1 -> 2 (swell third follows chord, else key scale,
else none). Only this engine's outputs moved; the regenerated catalog changed 1 of 292 fixtures.

| File | Old | New | How |
|---|---|---|---|
| docs/catalog/fixtures.json, `ambient_texture` | sha256 ff424f03fe89..., version 1 | sha256 021a6489e508..., version 2 | regenerated (`catalog_tool fixtures`) |
| docs/lab/reference/catalog/strategies.md, row 115 | version 1, `ff424f03fe89` | version 2, `021a6489e508` | regenerated with the fixtures |
| tests/fixtures/catalog_baseline_118.json, `ambient_texture` | sha256 ff424f03fe89..., version 1 | sha256 021a6489e508..., version 2; old hash kept as `version_1_sha256` with `version_2_reason` | edited, old value kept |
| tests/fixtures/pins-manifest.json, catalog_baseline_118 entry | count 118 | count 119 (new value added, old value kept) | `goldens check-pins` OK |
| docs/lab/engineering/benchmarks/round1-baseline.json (frozen, MG-141) | strategies[2] fingerprint ff424f03..., mean_abs_interval 4.000000, pc_hist[5] 1, pc_hist[6] 1, pitch_max 78 | 021a6489..., 3.857143, 2, 0, 77 | not edited; recorded in engine-version-changes.json |
| docs/lab/engineering/benchmarks/round2-comparative-tuning.json (frozen, MG-286) | A1 P001 2026 6d9d2774...; A2 P001 2026 f425aa80... | A1 bca4e2f1..., A2 b97c225d... (outcomes O5 0.521127 / 0.534247) | not edited; recorded in engine-version-changes.json |

Follow-ups (not changed here; Clarifications): src/generators/rhythm_arrangement.cpp:284 falls back to a tonic major
triad when no chord sounds, and :258 steps by major thirds (`root + 4 * idx`); neither engine sounds in P001 A1/A2.
Not from this feature: `ux.inventory_drift` (QMessageBox from MG-1041 via the dcccaded1 merge) and the pre-existing
governance failures (r6_evidence_build_record, r8_dispositions G2 rows, r8_loc_census resources/).

## Dependencies

T001 → T002 → T003/T004 (US1 tests) and T005 (US2 test) → T006 → T007 → T008 → T009. US1 and US2 share the engine
change T006; both tests are written first and fail before it.

## Parallel examples

T003 and T005 touch different files and can be written together.

## Implementation strategy

MVP is US1 (the FB-028 acceptance); US2's unit slot pins the rule for every key. Coverage: FR-001 T002/T006,
FR-002 T005(2)/T007, FR-003 T003/T005/T006, FR-004 T006 (no other file), FR-005 T003/T004, FR-006 T005, FR-007 T008.
