# Tasks: MG-623 Song-level metrics

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md)
**Tests**: required (constitution V, test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Record the pre-feature probe (160-bar `generate --prompt "lofi hip hop" --seed 1`, `analyze` on .mid and .mgproj) and the fit.py outputs of the eight lab songs (seed 1, read-only) in .autonomy/evidence/MG-623/
- [X] T002 Add empty-API stubs so tests compile: `MetricKind::Guard`, `TrackChordFit`, `melodyChordFitByTrack`, `SongSegment`, `songContrastSegments`, `computeSongDescriptors` declarations in include/midigenesis/analysis/metric_registry.h and stub definitions in src/analysis/metric_song.cpp (returning empty), re-run `cmake --preset windows-msvc` and `windows-msvc-core`

## Phase 2: Foundational (tests first)

- [X] T003 Write the Qt-free known-answer check tests/core_standalone/song_metrics_check.cpp (fixture builders: chords, sections with types and ENERGY, melody tracks) and register `core.song_metrics` in tests/CMakeLists.txt (mg_core_tests runner, every preset, PASS_REGULAR_EXPRESSION "song_metrics_check: OK")
- [X] T004 [P] Write the lab parity oracle tests/oracles/song_fit_oracle.py (compile docs/lab/songs/*.mgl read-only with `mgl compile --seed 1 --project` into the build tree, run `python -I docs/lab/songs/fit.py`, run `analyze`, compare per track within 0.02 and equal ranges; assert song-level fit for single-melody-track songs; log multi-track deltas; generate the 160-bar probe .mid and assert `song.section_contrast` confidence > 0) and register `oracle.song_fit` in tests/CMakeLists.txt under `if(Python3_FOUND)`
- [X] T005 Build Release, run `core.song_metrics` and `oracle.song_fit`, save the failing red-phase log to .autonomy/evidence/MG-623/red-phase.txt

## Phase 3: User Story 1 - melody-chord fit as the lab measures it (P1)

**Independent test**: `core.song_metrics` fit cases; `oracle.song_fit` per-track parity.

- [X] T006 [US1] Fixtures in song_metrics_check.cpp: all chord tones -> 1.0/1.0; 3 of 4 strong-beat notes chord tones -> 0.75; 3/4 counts the bar start only; duration-weighted chord-tone time with a known fraction; in-scale time with one chromatic note of known duration; tensions {2} turn a ninth into a chord tone (metadata `analysis.tensions`); weakest-section names the verse; no chord map / no melody -> unknown
- [X] T007 [US1] Implement `melodyChordFitByTrack` in src/analysis/metric_song.cpp: tracks with notes, not Drums/Percussion, not channel 9, score order; chord at onset = last chord by start with start <= t < start + duration; strong beat = tickInBar == 0 or (numerator == 4 and tickInBar == 2 * ppq) in the note's own bar; chord tones = pitchClasses plus (root + tension) mod 12; in-scale via the key scale (fallback major)
- [X] T008 [US1] Implement `song.melody_chord_tone_time`, `song.melody_strong_beat_chord_tones`, `song.melody_in_scale_time` (pooled over `melodySource(c).tracks`) and `song.melody_fit_section_min` (sections with >= 4 strong-beat melody notes, min, first on ties, names the section) in src/analysis/metric_song.cpp
- [X] T009 [US1] Add `songMetrics` and `melodyChordFit` blocks to `analyze` in src/cli/main.cpp per contracts/analyze-song-blocks.md (existing keys unchanged)

## Phase 4: User Story 2 - section contrast with real confidence (P1)

**Independent test**: `core.song_metrics` contrast cases; `oracle.song_fit` probe check.

- [X] T010 [US2] Fixtures: two declared sections with known d, p, a -> hand-computed D; 160-bar no-section fixture -> 20 blocks, confidence 1.0, explanation says 8-bar blocks; trailing block of 4 bars kept, 3 bars dropped; 12-bar no-section piece -> unknown; segment without pitched notes uses the two other components
- [X] T011 [US2] Implement `songContrastSegments` and `song.section_contrast` (confidence min(1, measured bars / 64) x min(1, pairs / 3)) in src/analysis/metric_song.cpp

## Phase 5: User Story 5 - catalogue, sources, kinds (P1)

**Independent test**: registry assertions in `core.song_metrics`; `core.metric_baseline`; `core.metric_catalog_target`.

- [X] T012 [US5] Registry assertions in song_metrics_check.cpp: eight `song.*` specs in order after `audio`, kinds as data-model.md, non-empty source naming S1114/S1115/S1116/S1120/S1121 as applicable, formula/fixture/unknownWhen non-empty, `kindName(MetricKind::Guard) == "guard"`, `computeAllMetrics` contains all eight
- [X] T013 [US5] Wire the family: `detail::songSpecs`/`computeSongMetrics` in src/analysis/metric_families.h, `buildRegistry`, `computeExtendedMetrics`, `computeFamilyMetrics("song")`, `familySource("song")`, `kindName` guard and catalogue text for the guard kind in src/analysis/metric_registry.cpp
- [X] T014 [US5] MCP kind filter enum adds `guard` in src/mcp/inspection_tools.cpp; guard caveat in src/orchestration/agent_findings.cpp
- [X] T015 [US5] Regenerate docs/metrics/metric-catalog.md and docs/metrics/metric-registry.json with `metric_tool write-docs docs/metrics`; regenerate MCP interop expected files from actual output (version -> @VERSION@) if `tools/list` changed

## Phase 6: User Story 3 - chorus hook (P2)

- [X] T016 [US3] Fixtures: identical choruses -> recurrence 1.0; chorus transposed a fourth -> 1.0; second chorus with 3 of 7 intervals matching -> 3/7; verse containing the hook -> distinctiveness 0; verse with no matching positions -> 1.0; no chorus / one chorus -> unknown recurrence
- [X] T017 [US3] Implement `song.hook_recurrence` and `song.hook_distinctiveness` in src/analysis/metric_song.cpp (hook = intervals of the first min(8, n) melody-line notes of the first chorus, n >= 4; best positional match over windows; sequences shorter than the hook compared at offset 0)

## Phase 7: User Story 4 - energy curve (P2)

- [X] T018 [US4] Fixtures: measured energy a monotone, equally spaced image of the plan -> 1.0; inverted plan -> known value; flat plan -> unknown; two sections -> unknown; explanation names the largest-gap section
- [X] T019 [US4] Implement `song.energy_curve_fit` in src/analysis/metric_song.cpp

## Phase 8: Polish and verification

- [X] T020 Update hard-coded metric totals in existing tests (tests/unit/test_metric_*.cpp, test_mcp_inspection.cpp, test_calibration.cpp, oracles) only where they assert exact counts
- [X] T021 [P] Design note docs/round5/research/song-level-metrics.md (sources, formulas, fit.py parity table, limitations); run `python -I scripts/research_check.py`
- [X] T022 Build Release and core-release (-j 16), run `core.song_metrics`, `oracle.song_fit`, metric/analysis/mcp/oracle regressions in both presets; save logs and source revision under .autonomy/evidence/MG-623/
- [X] T023 Record fixture/hash changes (docs/metrics, interop expected files) with old/new SHA-256 in .autonomy/evidence/MG-623/

## Optional real validation (not required, not run)

- Owner listening of hook/contrast readings on lab songs: human-only, out of scope; no provider runs.

## Requirement map

| Requirement | Tasks / tests |
|---|---|
| FR-001, FR-009, FR-013, SC-004 | T012-T015 |
| FR-002, FR-003, FR-004, FR-012, FR-014, SC-001 | T006-T009, T004 |
| FR-005, SC-002 | T010-T011, T004 |
| FR-006 | T016-T017 |
| FR-007 | T018-T019 |
| FR-008, SC-003 | T006, T010, T016, T018 |
| FR-010, FR-011, SC-005 | T015, T020, T022, T023 |

## Dependencies

Setup -> Foundational -> US1, US2, US5 (any order, same source file so sequential) -> US3, US4 -> Polish. T004 is
parallel to T003 (different files). MVP: US1 + US2 + US5.

## Phase 9: Convergence

- [X] T024 Measure the song family on the real 160-bar probe (about 7000 notes) by timing computeSongDescriptors through a project load in the oracle path and record it in .autonomy/evidence/MG-623/ per NFR-002 (partial)
