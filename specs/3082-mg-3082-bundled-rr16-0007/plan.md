# Implementation Plan: MG-3082 Whole-song zoom frame budget on notes100k

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary (design since ruling 571, 2026-12-30)

`rr16` in tests/core_standalone/whole_song_bench_check.cpp warms up once, makes five runs of 20 warm frames on notes100k and
prints every p95. One judgement (`rr16Faults`) says what is wrong: a click on another note in any run, or no run within the
limit. In the gate the limit is 100 ms, because the gate machine is loaded; `rr16_alone`, run by hand with nothing else on the
machine, uses the 33 ms promise. The same judgement must refuse two planted renderers: one that prepares while drawing and is
slow in every frame, and one whose clicks find another note. The two limits are checked with fixed numbers. Debug builds only
report the time. Registered as `backlog.rr16_0007.ac01_notes100k_p95_required`.

## First design (2026-12-22, replaced)

Test-only change in tests/core_standalone/whole_song_bench_check.cpp. Add `void rr16()`:
1. `productCase` with `BenchOptions{warmFrames = 20, enforceTarget = true}` on `sceneOf("notes100k")` with the product `ProductFrameRenderer`; expects `rep.pass()`, `rep.mismatches == 0`, and in NDEBUG `rep.targetEnforced && rep.target33 == "met" && rep.p95 < kWholeSongTargetMs` (whole_song_bench.h: `kWholeSongTargetMs = 33.0`, `BenchOptions::enforceTarget` "honoured only in optimized builds"); in debug builds `!rep.targetEnforced` and the timing is printed only.
2. The planted case: `DeferredPlant` (the existing plant whose preparation step is skipped and done while drawing) on notes100k with `enforceTarget = true`; in NDEBUG expects `has(rep.failures, "bench.target_missed")`.
`productCase` gains an optional `bool enforce = false` parameter and returns its report, so ac01/ac02 calls are unchanged. The `MG_TEST_MAIN_ARGS` dispatch adds `rr16` (also run by "all"). tests/core/CMakeLists.txt after line 2211 registers `backlog.rr16_0007.ac01_notes100k_p95_required` (`COMMAND mg_core_tests whole_song_bench_check rr16`, PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK", TIMEOUT 900, RUN_SERIAL TRUE like ac02/ac03).

No product code changes. If the product renderer misses 33 ms on the gate host, the implementing agent reports the measured p95 and the lead decides (renderer work under this id, or the ruling in spec Clarifications Q1).

## Edit path and song kinds

None: the bench reads a generated scene (include/midigenesis/pianoroll/stress.h, seed and constants only) and edits nothing.

## Technical Context

**Language/Version**: C++20, Qt-free core test (mg_core_tests)
**Testing**: backlog.rr16_0007.ac01_notes100k_p95_required
**Constraints**: optimized build for the timing; RUN_SERIAL; no I/O, no provider
**Scale/Scope**: about 1 h; no split

## Constitution Check

- Qt-free core: test links mg_core only. PASS
- No fixture or corpus read; generated scene. PASS
- Offline. PASS
Re-check after design: PASS.

## Project Structure

```text
tests/core_standalone/whole_song_bench_check.cpp
tests/core/CMakeLists.txt
```

## Complexity Tracking

None.
