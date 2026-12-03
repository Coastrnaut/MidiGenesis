# Tasks: Cross-track album metrics (MG-630)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/album-metrics.md](contracts/album-metrics.md), [quickstart.md](quickstart.md)

Test-first: the tests below are requested by the constitution (V) and the feature acceptance.

## Phase 1: Setup

- [X] T001 Declare the album metrics interface (types, constants `kMinMotifNotes = 3`, `kFlatEpsilon = 1e-9`, `kMaxExampleHits = 8`, functions) in include/midigenesis/composer/album_metrics.h with stub bodies returning empty results in src/composer/album_metrics.cpp so tests compile
- [X] T002 Register CTest `core.album_metrics` (program album_metrics_check, arg the album fixture dir, PASS_REGULAR_EXPRESSION "album_metrics_check: OK") in tests/CMakeLists.txt and re-run `cmake --preset windows-msvc` and `windows-msvc-core`

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/album_metrics_check.cpp: motif shape (BEACON 9 notes, 8 intervals; too-short motif; invalid body ws.album.bible), synthetic line hit counts per form and rhythm label (SC-003, FR-001, FR-002), drum exclusion and top-note reduction (FR-003), tag and transposition fields (FR-004)
- [X] T004 Extend album_metrics_check.cpp with the fixture EP oracle: compile 4 plans, BEACON in first-light/squall-line/ignition (not long-watch), TIDE in all 4; inversion hits in ignition and squall-line; scaled rhythm for BEACON in first-light and TIDE in long-watch; both recurring (SC-001, FR-005)
- [X] T005 Extend album_metrics_check.cpp with curve oracles: fixture plan-energy 0.516667/0.779167/0.820833/0.464706 and tempo 84/124/116/92 with differences, "uud"/"udd", peak/trough/range/direction changes; synthetic density and combined energy; absent values for a planned-only track (SC-002, FR-006, FR-007b); size mismatch error ws.album.metrics; empty album and empty bible
- [X] T006 Build Release, run `ctest -R core.album_metrics` and save the failing output to .autonomy/evidence/MG-630/red-phase.log

## Phase 3: User Story 1 - motif recurrence (P1)

- [X] T007 [US1] Implement `motifShape` (MGL THEME body via mgl::parseText + mgl::resolveMotifs; pitches without rests; onsets including rests) in src/composer/album_metrics.cpp
- [X] T008 [US1] Implement `searchLines` (non-drum tracks, highest note per onset, onset order) and `findMotif` (four forms, every start position, transposition, rhythm exact/scaled/free, MG-615 tag) in src/composer/album_metrics.cpp
- [X] T009 [US1] Implement the motif part of `measureAlbum` (per-track results, tracksWith, recurring, status searched/too_short) in src/composer/album_metrics.cpp

## Phase 4: User Story 2 - curves (P1)

- [X] T010 [US2] Implement `albumCurve` (differences, u/d/=/? directions with kFlatEpsilon, first peak/trough, range, direction changes) and the four curves plus summary values and `albumMetricSpecs` in src/composer/album_metrics.cpp
- [X] T011 [US2] Implement `albumMetricsToJson` (schema mg.album.metrics/1, labels kind guard|descriptor) in src/composer/album_metrics.cpp

## Phase 5: User Story 3 - CLI (P2)

- [X] T012 [US3] Extend tests/scripts/album_cli_check.py: `album metrics --json` returns the motif table and curves, exits 0, revision unchanged; without an album it refuses like `album check`
- [X] T013 [US3] Add the read-only verb `metrics` (text and --json) and usage line to src/cli_ws/ws_cli.cpp using AlbumService::readings and exportInputs

## Phase 6: Polish

- [X] T014 Build Release and core-release; run core.album, core.album_metrics, workspace.album_cli and related ws CLI tests; save logs to .autonomy/evidence/MG-630/
- [X] T015 [P] Write .autonomy/evidence/MG-630/README.md with hand-computed vs measured values, limitations (chromatic only, one EP) and acceptance mapping
- [X] T016 Merge main, rebuild, rerun targeted tests, commit

## Dependencies

T001-T002 -> T003-T006 -> US1 (T007-T009) and US2 (T010-T011) -> US3 (T012-T013) -> T014-T016. US1 and US2 touch the
same source file, so they run sequentially.

## Parallel opportunities

T012 (Python test) can be written in parallel with T007-T011; T015 in parallel with T014.

## Implementation strategy

MVP = US1 + US2 (core metrics with the oracle); then the CLI verb.

## Requirement map

FR-001/002/003/004 -> T003, T008; FR-005 -> T004, T009; FR-006/007 -> T005, T010; FR-008 -> T010, T011;
FR-009 -> core-only build T014; FR-010 -> T012, T013; FR-011 -> core.album in T014.

## Phase 7: Convergence

- [X] T017 Add a symmetric motif (prime equals its retrograde inversion) to tests/core_standalone/album_metrics_check.cpp and assert both forms are counted at the same place per Spec Edge Cases (partial)
- [X] T018 Align the findMotif and searchLines signatures in specs/630-mg-630-cross-track-album-metrics/contracts/album-metrics.md with include/midigenesis/composer/album_metrics.h per plan: contract (partial)
