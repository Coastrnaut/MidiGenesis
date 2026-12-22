# Tasks: MG-3082 Whole-song zoom frame budget on notes100k

**Input**: spec.md, plan.md, research.md, contracts/test-contract.md
**Tests**: this id is a test addition (no product code)

**CTest regex**: `^backlog\.(rr16_0007\.ac01_notes100k_p95_required|cap_0010\..*)$`

**Planted faults** (each must make the named test fail in an optimized build, then be reverted):
- PF-1 (in the test, always on): DeferredPlant on notes100k with the target required must report bench.target_missed; the test fails if it does not.
- PF-2 (temporary): set `enforceTarget = false` in the new product case -> the NDEBUG `targetEnforced` expectation fails backlog.rr16_0007.ac01_notes100k_p95_required.
- PF-3 (temporary): lower the threshold to 1 ms in the expectation (`rep.p95 < 1.0`) -> the test fails, proving the timing is really checked.

## Phase 1: Setup

- [ ] T001 Read tests/core_standalone/whole_song_bench_check.cpp (productCase 91-111, DeferredPlant, ac02 enforce block, MG_TEST_MAIN_ARGS 195-206), include/midigenesis/pianoroll/whole_song_bench.h (kWholeSongTargetMs, BenchOptions, WholeSongFrameReport) and tests/core/CMakeLists.txt:2203-2211

## Phase 3: User Story 1 - notes100k draws within the budget (P1)

**Goal**: the product renderer's notes100k p95 at whole-song zoom is required below 33 ms in optimized builds.
**Independent test**: backlog.rr16_0007.ac01_notes100k_p95_required.

- [ ] T002 [US1] Give `productCase` an optional `bool enforce = false` parameter that sets `o.enforceTarget`, and make it return the `WholeSongFrameReport` (an empty report when the scene is missing) in tests/core_standalone/whole_song_bench_check.cpp; existing calls unchanged (they ignore the result)
- [ ] T003 [US1] Add `void rr16()` in tests/core_standalone/whole_song_bench_check.cpp: `const auto rep = productCase("notes100k", 20, true)` (its own `rep.pass()` already fails on a miss in optimized builds); then on `rep` expect, under `#ifdef NDEBUG`, `rep.targetEnforced`, `rep.target33 == "met"` and `rep.p95 < kWholeSongTargetMs`, else `!rep.targetEnforced`; `rep.mismatches == 0` in every build; then DeferredPlant on notes100k with `enforceTarget = true`, expecting `has(rep.failures, "bench.target_missed")` under NDEBUG and `!rep.targetEnforced` otherwise; print both reports
- [ ] T004 [US1] Add `if (which == "rr16" || which == "all") rr16();` to the MG_TEST_MAIN_ARGS dispatch
- [ ] T005 [US1] Register in tests/core/CMakeLists.txt after line 2211: `add_test(NAME backlog.rr16_0007.ac01_notes100k_p95_required COMMAND mg_core_tests whole_song_bench_check rr16)` with PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK", TIMEOUT 900, RUN_SERIAL TRUE, and a `# MG-3082` comment

## Phase 4: Polish

- [ ] T006 Run the regex in the Release (optimized) build through the test token; record the printed notes100k p95. If it is 33 ms or more, stop and report the number to the lead (spec Edge Cases), do not loosen the test
- [ ] T007 Run PF-2 and PF-3 one at a time, record each failure, revert; PF-1 is part of the test

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 (one file each step; no parallel work).

## Strategy

One commit after T005, one after T006/T007 with the measured p95 in the message.
