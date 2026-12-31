# Tasks: Active-track edit latency on a huge score (MG-2500)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 877, 4222 and 5984 Passed. "night B3" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3 (kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: spec.md, plan.md, data-model.md, contracts/bench-active-track-edit.md
**Feature CTest regex**: `^backlog\.r8_227\.ac01$`; targeted with `^core\.large_song_path$` (tests/performance.cmake:32) and
`^cli\.r6_bench_smoke$` (tests/cli/CMakeLists.txt:1477).
**Planted faults** (each must turn ac01 red):
- PF-1: the measurement calls `Scene::build` instead of `Scene::rebuild(edited, previous)` -> reuse 0, not 6.
- PF-2: the edit touches a second track -> reuse 5, not 6.
- PF-3: MG-430 behaviour reverted to its passed state (the per-track scene reuse that `Scene::rebuild` added on top of
  the MG-430 index, MG-551 follow-up, removed) -> reuse 0 (the ledger's fail note).
- PF-4: active p95 not below full p95 in an optimised build -> ordering assertion fails.

## Phase 1: Setup

- [x] T001 (gate 32; night B3) Register tests/core_standalone/mg2500_active_track_edit_check.cpp in tests/performance.cmake after large_song_path_check (~line 30): `mg_test_program(mg_core_tests mg2500_active_track_edit_check ...)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.r8_227.ac01 ...)` with PASS_REGULAR_EXPRESSION "mg2500_active_track_edit_check: OK", TIMEOUT 900, RUN_SERIAL TRUE; add governance rows (core-step-dropped-tests.tsv, honesty-reasons.json) only if those checks ask.

## Phase 2: Foundational

- [x] T002 (gate 32; night B3: the fields are reusedMin, reusedMax and an empty error, not {min, max} and null) Declare `ActiveTrackEditTiming` (data-model.md fields; reused {min, max}; `error` "string | null") and `activeTrackEditTiming(const Composition&, StableId activeTrack, int warmup, int iterations, int fullWarmup, int fullIterations)` in include/midigenesis/pianoroll/edit_latency.h (new, Qt-free, steady clock).

## Phase 3: User Story 1 - edit latency on the active track (P1)

- [x] T003 (gate 32; night B3) [US1] Write the test: `roll::makeStressCase("notes1m")`, lead track; 3 warm-ups + 20 edits: every rebuild reuses 6 of 7; full rebuild (2 + 5) reuses 0; in optimised builds active p95 < full p95 and < 250 ms; non-optimised builds print timings and assert only reuse (PF-1..PF-4).
- [x] T004 (gate 32; night B3) [US1] Implement src/pianoroll/edit_latency.cpp: edit the lead track's notes in song order (pitch +1, folded to 0 above 127) on a working copy; time `Scene::rebuild(edited, previous)` (include/midigenesis/pianoroll/scene.h:98) and read `reusedTracks()`; time `Scene::build(edited)` for the full rebuild; nearest-rank p95 and max; set `error` from the stress or scene error code.
- [x] T005 (gate 32; night B3) [US1] Add the `active_track_edit` block inside `editLatencyJson` (src/cli/studio/studio_bench.cpp:289) per the contract, with the rule text, `comparable` from the bench's existing build label, failure entry `edit_latency/active_track_edit` in the run's failed list (~line 793), and the `active_track_edit` boolean in the params schema (~line 844, default true).
- [x] T006 (gate 32; night B3) [US1] Document the block in docs/cli/README.md#benchmark-reports (one paragraph).

## Phase 4: Polish

- [x] T007 (gate 32; night B3) Regenerate any interface or schema golden the bench params change touches; run the targeted tests through the test pool; record that no metric, registry row, CHART input or existing report field changed.

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T006 -> T007.

## Parallel examples

T003 (test) beside T004 (implementation); T006 beside T005.

## Implementation strategy

One story, about 1.5 h; no split. No research ruling needed.

## Phase 5: Convergence

- [x] T008 (gate 37, run 20261231T091106Z at 68740bde79, C:/GIT/MidiGenesis-tmp/evidence-backup-g37/test-product.log, sha256 78a706ac24: backlog.cap_0315.ac01_edit_latency_three_numbers no. 4237 Passed; independent reader: met, the whole block with three planted wrong blocks, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-2500, sha256 7a7634b9c5, read at 8bac560fe5) Check the `studio bench run` report block itself in a gate test (tests/cli/bench/edit_latency_check.cmake or a new case): `edit_latency.active_track_edit` holds case notes1m, notes 1000000, active_track, warmups 3, edits 20, active and full median_ms/p95_ms/max_ms, reused min = max = 6, and the exact rule text "one note edit on the active track to a rebuilt scene; the scene takes over every untouched track", per FR-001, FR-002, SC-001 (partial)
- [x] T009 (the same log and test, no. 4237 Passed; independent reader: met, the run with the false parameter, C:/GIT/MidiGenesis-tmp/closeout/reads-low-1-fixed-1231.md, section MG-2500, sha256 7a7634b9c5, read at 8bac560fe5) Add a gate case that runs `studio bench run --params {"large_only":true,"active_track_edit":false}` and asserts `edit_latency` has no `active_track_edit` key and its other keys are unchanged, per FR-006 (missing)

As built (2026-12-31, branch fix/night-small-1), for the reader of T008 and T009: both are in
tests/cli/bench/edit_latency_check.cmake (gate test backlog.cap_0315.ac01_edit_latency_three_numbers), with three planted
blocks that must be refused. Run once by hand with a studio host built at feb33725d3: OK
in 15 s; not run in a build of this branch yet.
