# Tasks: Memory growth over many edits and a withheld claim on a loaded host (MG-2561)

**Input**: specs/2561-mg-2561-extends-mg-542-performance-baseline/ (plan.md, spec.md, data-model.md, contracts/baseline-v2.md)

**Tests**: requested by the ledger (backlog.r8_288.ac01; AC-2 gets backlog.r8_288.ac02).

## Phase 1: Setup

- [X] T001 Confirm `platform::processMemory()` gives current `workingSet` and `privateBytes` on all three platforms (include/midigenesis/core/platform.h)

## Phase 2: Foundational

- [X] T002 Switch the tool to schema `mg.studio.baseline.v2` and add the `--growth-edits N --growth-step S` options (defaults 120/20; "both are at least 1 and the step divides the edits", else usage exit 2) in tests/tools/studio_baseline.cpp

## Phase 3: User Story 1 - memory growth across many edits (P1)

**Independent Test**: `ctest -R "^backlog\.r8_288\.ac01$"` prints `edit_growth_check ac01: OK`.

- [X] T003 [US1] Add the `edit_growth` child journey in tests/tools/studio_baseline.cpp: one attached StudioDocument on the stress song; edit i sets velocity of note (i - 1) mod 64 of track 2 to 20 + (i mod 100), apply + flushAutosave; samples at 0, S, ..., N edits (`working_set_bytes`, `private_bytes`); `growth_working_set_bytes`, `growth_private_bytes` = last - first; `growth_private_bytes_per_edit` rounded to 0.01; `output_hash` = hash of the final song; failure gives status failed with a reason
- [X] T004 [US1] Run `edit_growth` from the parent (child args EDITS STEP) and include it in the default journey list in tests/tools/studio_baseline.cpp
- [X] T005 [US1] Add the v2 growth rules to tools/repo_check/checks/perf_baseline.cpp (v1 unchanged; edit_growth required once in v2; sample count (edits/step)+1, edit counts 0, step, ...; bytes > 0; totals equal last - first; per-edit within 0.01; output_hash hex; timing rules not applied to edit_growth)
- [X] T006 [P] [US1] Planted fixtures tests/fixtures/perf/baseline_v2_valid.json, baseline_v2_no_growth.json, baseline_v2_bad_growth.json
- [X] T007 [US1] Test driver tests/perf/edit_growth_check.cmake mode ac01: run the tool with `--journeys edit_growth --growth-edits 6 --growth-step 2` and assert the record structure; run the checker on the three fixtures (valid OK; no_growth and bad_growth fail with their messages)

## Phase 4: User Story 2 - loaded host withholds the claim (P1)

**Independent Test**: `ctest -R "^backlog\.r8_288\.ac02$"` prints `edit_growth_check ac02: OK`.

- [X] T008 [US2] Write the top-level `claim` {status measured|withheld, reason naming load_before and load_after} in tests/tools/studio_baseline.cpp
- [X] T009 [US2] Add the claim rules to tools/repo_check/checks/perf_baseline.cpp (missing or invalid; withheld iff loaded_host; `--baseline` refuses withheld)
- [X] T010 [P] [US2] Planted fixtures tests/fixtures/perf/baseline_v2_loaded_withheld.json, baseline_v2_loaded_measured.json, baseline_v2_no_claim.json
- [X] T011 [US2] Driver mode ac02 in tests/perf/edit_growth_check.cmake: loaded_withheld passes as smoke and fails with --baseline; loaded_measured and no_claim fail

## Phase 5: Polish

- [X] T012 Register `backlog.r8_288.ac01` and `backlog.r8_288.ac02` in tests/performance.cmake (offscreen, TIMEOUT 300) and pass `--growth-edits 20 --growth-step 5` in tests/perf/studio_baseline_smoke.cmake
- [X] T013 Add the dropped-list rows for the new tests if the core filter drops them (tests/governance/gate_core_step/core-step-dropped-tests.tsv), only when they are registered in the core build (not needed: both tests are registered inside the Qt block of tests/performance.cmake, so the core build never has them)
- [ ] T014 Build mg_studio_tests and mg_repo_check; run `^backlog\.r8_288\.` and `^perf\.studio_baseline_(smoke|checker|record)$`

## Dependencies

T002 before T003/T004/T008; T005/T009 (same file) sequential; fixtures [P]; T007 after T004-T006; T011 after T008-T010; T012-T014 last.

## Implementation Strategy

US1 then US2; commit after each story.
