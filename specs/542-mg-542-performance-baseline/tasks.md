# Tasks: MG-542 Performance baseline

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/baseline-report.md](contracts/baseline-report.md)
**Tests**: required (constitution V, test-first).

## Phase 1: Setup

- [X] T001 Register sources S750 (PROCESS_MEMORY_COUNTERS_EX) and S751 (GetSystemTimes) in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; notes in docs/round3/research/performance-baseline.md
- [X] T002 Create tests/performance.cmake (included from tests/CMakeLists.txt) for the MG-542.. performance tools and tests

## Phase 2: Foundational (tests first)

- [X] T003 Write scripts/perf_baseline_check.py per contracts/baseline-report.md (schema `mg.studio.baseline.v1`; journeys "exactly paint, edit, save, open, generate, playback"; "0 <= p50 <= p95 <= max; mean <= max"; hash "64 lowercase hex"; `--baseline` requires "Release" and reps >= 10; personal-path patterns rejected)
- [X] T004 [P] Fixtures tests/fixtures/perf/baseline_valid.json and negative fixtures baseline_missing_journey.json, baseline_bad_stats.json, baseline_missing_metadata.json, baseline_debug.json; the personal-path case is built at run time from the valid fixture (no tracked file holds a profile-like path)
- [X] T005 Register CTest perf.studio_baseline_checker (valid accepted, each negative rejected, debug rejected with --baseline) in tests/performance.cmake; record the red-phase run (checker missing) in .autonomy/evidence/MG-542/red-phase.log

## Phase 3: User Story 1 - six journeys (P1) MVP

- [X] T006 [US1] tests/tools/studio_baseline.cpp child `run`: journeys paint, edit, save, open, generate, playback per plan.md, warm-ups, timings, nearest-rank stats, PROCESS_MEMORY_COUNTERS_EX peaks, per-repetition output hash equality (failed journey status + error)
- [X] T007 [US1] studio_baseline parent `baseline`: sequential QProcess children, report assembly, atomic write, exit codes 0/1/2/3
- [X] T008 [US1] CTest perf.studio_baseline_smoke: tool with --warmup 1 --reps 3 into the build directory, then checker --smoke

## Phase 4: User Story 2 - metadata (P1)

- [X] T009 [US2] Metadata in studio_baseline.cpp: cpuid brand, logical processors, GlobalMemoryStatusEx, QSysInfo OS + kernel, _MSC_FULL_VER, qVersion, MG_BUILD_CONFIG compile definition, platform, --revision, UTC timestamp, GetSystemTimes load before/after, loaded_host (> 0.5)

## Phase 5: User Story 3 - recorded baseline with variance (P2)

- [X] T010 [US3] Run the Release baseline twice natively (.autonomy/evidence/MG-542/baseline-run1.json, baseline-run2.json), write the per-journey comparison (both p50, relative difference, load) to .autonomy/evidence/MG-542/comparison.md
- [X] T011 [US3] CTest perf.studio_baseline_record: checker --baseline over the two recorded reports

## Phase 6: Polish

- [X] T012 Summarize the baseline, hardware, load and limits in docs/round3/research/performance-baseline.md
- [X] T013 Release build -j 16, targeted ctest (perf.studio_baseline*, roll regression), Qt-free core build + core ctest; .autonomy/evidence/MG-542/verification.log

## Dependencies

T003-T005 before T006; T006-T009 before T010-T011. US1 and US2 share studio_baseline.cpp (sequential). MVP: US1.

## Parallel examples

T001 and T004 touch different files and can run alongside T003.

## Real-validation (owner, optional)

A run on a designated reference host (idle, console session) is owner-pending; this feature records this host only.
