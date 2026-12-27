# Outside converge: MG-3082

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (gaps 7)

Product path (shared by all rows): studio piano roll, src/gui/pianoroll_raster.cpp:651 builds the frame with
`buildDrawListCached(...)` and :1448 resolves clicks with `hitTest(...)`; the bench's `ProductFrameRenderer`
(src/pianoroll/whole_song_bench.cpp:95-104) calls the same two functions, measured by `measureWholeSong` (:163).
The feature itself is a test addition (no product code), and none of it is on disk: tests/core_standalone/whole_song_bench_check.cpp
has no `rr16()` (dispatch :198-201 has ac01..ac03 only), `productCase` (:91-111) takes no enforce flag, and
tests/core/CMakeLists.txt registers no `backlog.rr16_0007.*` (cap_0010 block :2523-2530). Every tasks.md box T001-T007 is unticked.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | studio roll pianoroll_raster.cpp:651 -> buildDrawListCached; bench ProductFrameRenderer whole_song_bench.cpp:95-100. 33 ms on notes100k is only printed (`target33` "met"/"missed", check.cpp:108); never required | backlog.rr16_0007.ac01_notes100k_p95_required: not registered (not in gate) | none | yes (missing) |
| FR-002 | pianoroll_raster.cpp:1448 -> hitTest; bench whole_song_bench.cpp:102-104 | mismatches==0 on notes100k is checked by backlog.cap_0010.ac01_whole_song_zoom_hits (tier_gate; Passed) via check.cpp:101,115, but not in "the same run" as a required target (the new test does not exist) | none | yes (missing in new test) |
| FR-003 | n/a (test plant). DeferredPlant enforced only on song160 (check.cpp:149-164), not on notes100k | backlog.cap_0010.ac02_stress_scene_p95 (tier_gate; Passed) covers song160 only; the notes100k planted case is not written | `bench.target_missed` failure code; checked on song160 only | yes (missing) |
| FR-004 | n/a (build-mode rule). Existing `#ifdef NDEBUG` split only in ac02 (check.cpp:159-163) | no rr16 test | none | yes (missing) |
| FR-005 | n/a (test naming). cap_0010.ac01..ac03 unchanged (CMakeLists.txt:2523-2530); new test name absent | backlog.cap_0010.ac01/ac02/ac03 (tier_gate; Passed); backlog.rr16_0007.ac01_notes100k_p95_required not registered | none | yes (missing) |
| FR-006 | n/a: bench reads a generated scene (stress.h), no file or provider; holds for existing code, nothing new written | cap_0010.* Passed | none | no |
| SC-001 | as FR-001/FR-002 | not registered | none | yes (missing) |
| SC-002 | as FR-003 | not registered | none | yes (missing) |
| SC-003 | existing three tests unchanged | backlog.cap_0010.ac01_whole_song_zoom_hits, .ac02_stress_scene_p95, .ac03_forced_raster_click_identity; tier_gate; Passed | `whole_song_bench_check: OK`; checked by PASS_REGULAR_EXPRESSION | no |

## Gaps

1. FR-001 / SC-001: the notes100k 33 ms p95 is never required; the test `backlog.rr16_0007.ac01_notes100k_p95_required` was never written or registered (tasks T002-T005 not done).
2. FR-002: no run that requires the target and 0 mismatches together.
3. FR-003 / SC-002: no notes100k DeferredPlant with the target enforced.
4. FR-004: no debug/optimized split for the new test.
5. FR-005: the new test name is missing from the gate.
6. SC-002: same as 3 (row kept separate).
7. T006 (measured notes100k p95 on the gate host) was never recorded, so it is unknown whether the product renderer meets 33 ms.

tasks.md got `## Phase 5: Convergence` (T008-T011).
