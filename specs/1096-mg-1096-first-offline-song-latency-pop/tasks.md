# Tasks: First offline song and latency on the pop slice

**Input**: Design documents from `specs/1096-mg-1096-first-offline-song-latency-pop/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/first-song-record.md, quickstart.md

**Tests**: requested by the spec (journey, planted negative, record checks); written before the code they cover.

**Start rule**: implement waits for MG-1066, MG-1056 and MG-1073 to report done (schedule rule 2); timing work and the
owner task run only after Sat Dec 12 23:59 EST in released quiet windows (start WIN).

## Phase 1: Setup

- [ ] T001 Confirm MG-1066, MG-1056 and MG-1073 are on the candidate and note their SHAs in specs/1096-mg-1096-first-offline-song-latency-pop/plan.md divergence note (no plan FR/SC change)
- [ ] T002 [P] Create the record fixture folder tests/fixtures/first_song_record/ with a README-free valid record `valid.json` following data-model.md (`schema` "mg.first_song_record/1")

## Phase 2: Foundational

- [ ] T003 Add the record reader and validator (journey, timing, human_task rules from data-model.md "Validation rules") to tests/qt/test_first_offline_song.cpp as a `record` mode
- [ ] T004 [P] Add planted records to tests/fixtures/first_song_record/: `stale_human_sha.json`, `timed_differs.json`, `not_measured_no_reason.json`, `achieved_field.json`, `spy_nonzero.json`
- [ ] T005 Register `ux.first_offline_song_record` in tests/qt/CMakeLists.txt (TIMEOUT 300) requiring every planted record to be refused and `valid.json` accepted

**Checkpoint**: record contract enforced before any journey code.

## Phase 3: User Story 1 - First offline song with zero outbound calls (P1) MVP

**Independent test**: `ctest -R "^ux\.first_offline_song(_negative)?$"` on a clean temporary profile under the offline probe.

- [ ] T006 [US1] Write the planted-call negative mode in tests/qt/test_first_offline_song.cpp (one outbound attempt injected at a named step; the journey verdict must be `failed` with the step name)
- [ ] T007 [US1] Write the positive journey in tests/qt/test_first_offline_song.cpp: temporary clean profile, refuse when a key is stored (FR-001), steps quick_start, offline_choice, pop_recipe, generate (`bars` <= 8), audition, export in that order (FR-002)
- [ ] T008 [US1] Read transport counter deltas (attempts, hostLookups, networkObjects) before and after the journey from include/midigenesis/qt/transport_counters.h and require all 0 (FR-003)
- [ ] T009 [US1] Assert the visible offline announcement text and that no provider is contacted or retried (FR-004) in tests/qt/test_first_offline_song.cpp
- [ ] T010 [US1] Read the exported file with the independent reader tests/oracles/fileformat/smf.cpp and compare (track, pitch, start, end, velocity, channel) multisets with the auditioned sketch; set `events_equal` (FR-005)
- [ ] T011 [US1] Register `ux.first_offline_song` and `ux.first_offline_song_negative` in tests/qt/CMakeLists.txt, each run as `mg_repo_check offline-probe watch --deny-loopback --expect-exit 0 -- mg_studio_tests first_offline_song [--plant-call]` with QT_QPA_PLATFORM=offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300; the negative passes only when the journey verdict is `failed` naming the planted step (the planted call goes to the probe proxy sink, so the probe may also report exit 1); probe exit 2 makes the journey `not_run` with reason "network block unavailable" (FR-001, FR-003, FR-006)
- [ ] T012 [US1] Write the journey part of the record (`block_mechanism` "offline-probe watch", `probe_exit`, spy deltas, steps, `audio_output`) to the record path named by `--out`, bound to `candidate_sha` (FR-013)

## Phase 4: User Story 2 - Generation, render and preview timed apart (P2)

**Independent test**: timing mode without a release file writes `not_measured` with a reason and starts no timed work; with one, the record has 1 cold + 5 warm samples and `timed_equals_untimed` true.

- [ ] T013 [US2] Add the quiet-window gate to tests/qt/test_first_offline_song.cpp `--timing --release <file>`: host id, window id and end time must match, else `timing.status` = "not_measured" with reason and exit 0 (FR-008)
- [ ] T014 [US2] Time generation, render and preview (play command to first note-on delivered) apart with a steady clock; 1 cold sample then 5 warm (or the F06 manifest count); keep failed samples with reasons; discard and count samples after the window end (FR-007)
- [ ] T015 [US2] Run an untimed reference with the same brief and seed and set `timed_equals_untimed`; a difference fails the record (FR-009)
- [ ] T016 [US2] Write `summary` median_ms and max_ms per phase over warm ok samples and `target_first_sketch_s` 60 with no `achieved` field (FR-010)

## Phase 5: User Story 3 - Owner task record or "not evaluated" (P3)

**Independent test**: `ux.first_offline_song_record` refuses `stale_human_sha.json` and accepts a template row left as `not_evaluated`.

- [ ] T017 [P] [US3] Add the human-task template row (time_min, help, kept_material, frustration, next_change, sha) to tests/fixtures/first_song_record/human_task_template.json with `status` "not_evaluated"
- [ ] T018 [US3] Ensure the record writer copies the owner row only from the owner's file and sets `stale` when its sha differs from the candidate (FR-011); the tool never fills owner fields

## Phase 6: Polish

- [ ] T019 Run the feature tests through the test token: `ctest --preset agent-ninja-release -R "^ux\.first_offline_song" --timeout 900`, plus `^(governance|docs)\.` and the tests/qt area (cycle-time rule 2)
- [ ] T020 Run quickstart.md steps 1-2 and record the result; hand the record path to MG-1097
- [ ] T021 Confirm no file outside tests/qt/test_first_offline_song.cpp, tests/qt/CMakeLists.txt and tests/fixtures/first_song_record/ changed (FR-012)

## Dependencies

- Phase 2 before all stories. US1 before US2 (timing reuses the journey). US3 depends only on Phase 2.
- MG-1097 consumes the record after US1-US3.

## Parallel examples

- T002 and T004 (fixture files) in parallel; T017 in parallel with US1 work.

## Implementation strategy

MVP is US1 (offline first song with both proofs). US2 needs the measurement host and a released window; US3 needs
only the template. Every task ends with a commit.
