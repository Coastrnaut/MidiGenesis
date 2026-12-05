# Tasks: MG-616 Example corpus repair

**Input**: Design documents from `specs/616-mg-616-example-corpus-repair/` (spec, plan, research, data-model,
contracts/corpus-gate-test.md, quickstart)

**Tests**: Requested (test-first, constitution V). Test tasks precede the repair; a red-phase log is required.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Bind the feature with `python -I scripts/speckit_feature.py MG-616` (specs/616-mg-616-example-corpus-repair/)
- [x] T002 Build Release once (CLI + `mg_qt_tests`) in the slot; logs in .autonomy/evidence/MG-616/build-release-initial.log and build-red.log
- [x] T003 Merge main (MG-612, lead request) and reconfigure `cmake --preset windows-msvc` (log .autonomy/evidence/MG-616/configure.log)

## Phase 2: Foundational (blocking)

- [x] T004 Copy the unchanged pre-repair pop song to tests/fixtures/round5/pre-repair/pop_bright_window.mgl before any corpus edit (commit 50f66b50)
- [x] T005 Write tests/fixtures/round5/pre-repair/pre_repair.json: version 1, source commit 80828ab5, seed 1, `text_sha256` = "SHA-256 of the plan text with CR removed (LF bytes as stored in git)", `midi_sha256` = the pre-repair corpus pin 3f25f949...
- [x] T006 Write the evidence measurer .autonomy/evidence/MG-616/measure.py (+ summ.py) using the fit.py/melody.py definitions; record the baseline in .autonomy/evidence/MG-616/before.json

## Phase 3: User Story 1 + 2 - every song passes its gate; leads within two octaves (P1)

**Goal**: 9/9 songs pass the default hard gate; every LEAD-role track spans at most 24 semitones; no trill leads.
**Independent test**: `test_mgl_corpus` slot `everyPlanPassesGateAndLeadsStayInTwoOctaves` passes.

### Tests (first)

- [x] T007 [US1] Add slot `everyPlanPassesGateAndLeadsStayInTwoOctaves` to tests/unit/test_mgl_corpus.cpp: gate per manifest plan via `analysis::hardGate(..., {})`, LEAD span <= `kMaxLeadSpan` (24, `static_assert`), messages name file, track and span
- [x] T008 [US1] Record the red phase (unrepaired corpus fails on pop LEAD 36..96) in .autonomy/evidence/MG-616/red-phase.log

### Implementation (research.md R2/R3 decisions)

- [x] T009 [P] [US2] tests/fixtures/mgl/corpus/songs/pop_bright_window.mgl: LEAD `REGISTER D4..D5` (engine `contour_arch` kept; HOOK theme unchanged)
- [x] T010 [P] [US2] tests/fixtures/mgl/corpus/songs/rock_iron_road.mgl: LEAD `REGISTER E4..E5`; SOLO override `beam_search_melody` -> `motif_interpolation`
- [x] T011 [P] [US2] tests/fixtures/mgl/corpus/songs/house_night_signal.mgl: LEAD `REGISTER F4..F5`
- [x] T012 [P] [US1] tests/fixtures/mgl/corpus/songs/lofi_rain_study.mgl: BASS `REGISTER D1..D3` -> `E1..E3`
- [x] T013 [P] [US1] [US2] tests/fixtures/mgl/corpus/songs/jazz_late_set.mgl: BASS `Bb0..Bb2` -> `F1..F3`; SAX `beam_search_melody` -> `search_cadence_target` with `REGISTER Bb3..Bb4` (moved to D4..D5 in T030); TRUMPET `REGISTER F4..F5`
- [x] T014 [P] [US2] tests/fixtures/mgl/corpus/songs/ambient_tidal_glass.mgl: GLINT `REGISTER A4..A5`
- [x] T015 [P] [US2] tests/fixtures/mgl/corpus/songs/folk_hill_country.mgl: WHISTLE `REGISTER D5..D6`
- [x] T016 [P] [US1] tests/fixtures/mgl/corpus/songs/cinematic_northern_gate.mgl: LOW `REGISTER C1..C3` -> `E1..C3`
- [x] T017 [P] [US2] tests/fixtures/mgl/corpus/songs/latin_salt_harbor.mgl: FLUTE `contour_wave` -> `search_cadence_target` with `REGISTER G4..G5` (moved to A4..A5 in T030)
- [x] T017a [US1] tests/fixtures/mgl/corpus/exercises/ex11_walking_bass.mgl: BASS `REGISTER Bb0..Bb2` -> `F1..F3` (found by the new test: walking bass on MIDI 24 fails the gate)
- [x] T018 [US1] Keep every plan canonical: run `midigenesis mgl format`/validate on each changed plan; zero warnings; durations 285-315 s unchanged (existing slots `everyPlanValidatesCleanly`, `songsLastFiveMinutesAndExercisesAreShort`)

## Phase 4: User Story 3 - changed fingerprints recorded (P2)

**Goal**: every changed `midi_sha256` updated and explained; pre-repair copy pinned.
**Independent test**: `everyPlanCompilesAndReproducesItsPin` and `preRepairPopCopyIsPinned` pass; hash table complete.

- [x] T019 [US3] Add slot `preRepairPopCopyIsPinned` to tests/unit/test_mgl_corpus.cpp (text hash, MIDI pin, negative oracle: pre-repair lead span > 24)
- [x] T020 [US3] Update `midi_sha256` of every changed song in tests/fixtures/mgl/corpus/corpus.json from the seed-1 compile (same bytes as the test's `midiSha`)
- [x] T020a [US3] Add slot `changedPinsRecordOldHashAndReason` to tests/unit/test_mgl_corpus.cpp and record `previous_midi_sha256` + `pin_change` beside each changed pin in tests/fixtures/mgl/corpus/corpus.json (10 entries)
- [x] T021 [US3] Write .autonomy/evidence/MG-616/hash-changes.md: song, old hash (main 80828ab5), new hash, reason; list unchanged entries (exercises)
- [x] T022 [US3] Confirm other pins: tests/CMakeLists.txt `cli.mgl_corpus_*` (two-run compare, no hash) and docs/benchmarks/perf-baseline-v1.json (timing only) unaffected; note in hash-changes.md

## Phase 5: Polish and verification

- [x] T023 Record after-measurements .autonomy/evidence/MG-616/after.json and a per-song before/after table .autonomy/evidence/MG-616/before-after.md (gate, lead span, stepwise, entropy, strong-beat chord tones); cite before.json as the gate negative oracle (lofi, jazz, cinematic fail through the same `hardGate`)
- [x] T024 Build Release (`cmake --build --preset windows-msvc-release -j 16`), run `ctest --preset windows-msvc-release -R "test_mgl_corpus|test_mgl_robustness|test_mgl_schema|cli.mgl_corpus|cli.mgl_fuzz" -j 16` (existing slots cover FR-010 originality and NFR-002 determinism); log .autonomy/evidence/MG-616/ctest-release.log
- [x] T025 Qt-free core: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-release -j 16`, `ctest --preset windows-msvc-core-release -R "mgl" -j 16` (55/55; `test_mgl_corpus` is QtTest and runs in the Release suite only); log ctest-core.log
- [x] T026 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16` (repo hygiene, docs); log ctest-governance.log (98/103 pass; the 5 failures are ledger-count tests broken on main 992bf4df by the Round 5 ledger extension and read no file of this branch)
- [x] T027 Grep for any other reader of corpus songs (tests/docs/examples) and confirm no stale expectation (e.g. docs quoting corpus engines)
- [x] T028 Commit scoped changes on feat/mg-616-corpus-repair; merge main again before the final commit and rerun T024 targets

## Dependencies

- T004-T006 before any corpus edit; T007-T008 (red) before T009-T017.
- T009-T017 are independent files ([P]); T018, T020, T021 after them; T023-T026 after T020.
- US3 depends on US1/US2 repairs (pins follow the new bytes).

## Parallel example

T009..T017 touch one plan each and can be edited together; measure once with measure.py over the whole corpus.

## Implementation strategy

MVP = US1 (gate passes: T012, T013 bass, T016) - then US2 leads, then US3 pins. Optional real validation (listening)
is outside this feature and not claimed.

## Phase 7: Lead request after MG-619 (plan lint) merged

- [x] T029 Merge main (MG-615, MG-619); resolve the test_mgl_corpus.cpp slot conflict keeping MG-615's `themeRecurrenceIsMeasured`
- [x] T030 [US2] Give every melodic engine track of the nine songs and ex11 a REGISTER so `mgl validate --lint` reports no register/band finding (tests/fixtures/mgl/corpus/songs/*.mgl, exercises/ex11_walking_bass.mgl); tune with .autonomy/evidence/MG-616/collsweep.py so no song's collisions rise more than 0.05 (FR-011)
- [x] T031 [US3] Re-pin the 10 changed plans in tests/fixtures/mgl/corpus/corpus.json (previous hash stays the main original) and regenerate .autonomy/evidence/MG-616/hash-changes.md, after.json, before-after.md, lint-before.txt, lint-after.txt
- [x] T032 Replace the "MG-616 pending" corpus baseline in tests/core_standalone/mgl_lint_check.cpp with assertions: repaired plans have no error and only `lint.theme.*` findings, with exact per-plan counts (pop 3, cinematic 7, folk 4, lofi 5, others 0)
- [x] T033 Rebuild Release and core-release; rerun core.mgl_lint, test_mgl_corpus, mgl/cli corpus tests; log ctest-release-final.log and ctest-core-final.log
- [x] T034 [US3] Merge main (MG-622 melody guards): its `core.melody_guards` check needs a gate-failing song and read the corpus lofi song, which now passes. Pin the unchanged pre-repair lofi copy in tests/fixtures/round5/pre-repair/ (`pre_repair.json` entry with `negative_oracle` `hard_gate`; pop keeps `lead_span`), point tests/core_standalone/melody_guards_check.cpp at it, and rerun Release (84/84, ctest-release-post-mg622.log) and core-release (63/63, ctest-core-final.log)
