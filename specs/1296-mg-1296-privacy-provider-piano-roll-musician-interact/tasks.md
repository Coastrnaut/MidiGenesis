# Tasks: Whole-song zoom frame and hit check on the piano roll (MG-1296)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/whole-song-bench.md, quickstart.md
**Tests**: requested by the acceptance (`backlog.cap_0010.ac01..ac03`).

## Phase 1: Setup

- [X] T001 Register `whole_song_bench_check` (mg_core_tests, links mg_core) as CTest `backlog.cap_0010.ac01_whole_song_zoom_hits`, `backlog.cap_0010.ac02_stress_scene_p95`, `backlog.cap_0010.ac03_forced_raster_click_identity` (PASS_REGULAR_EXPRESSION "whole_song_bench_check: OK", ac02 TIMEOUT 900 RUN_SERIAL) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare wholeSongViewport, PixelBackend, FrameRenderer, ProductFrameRenderer, wholeSongClicks, drawnNoteAt, BenchOptions, WholeSongFrameReport ("frames >= 1; p50 <= p95 <= max"), measureWholeSong and wholeSongReportLine in include/midigenesis/pianoroll/whole_song_bench.h
- [X] T003 Implement PixelBackend (32-bit buffer, clipped fills and outlines, axis lines, texts counted, checksum) and wholeSongViewport (1600 x 512, rowHeight 4, zoom {1, max(1, ceil(endTick / 1600))}) in src/pianoroll/whole_song_bench.cpp

## Phase 3: User Story 1 - Click at whole-song zoom selects the drawn note (P1)

- [X] T004 [US1] Implement ProductFrameRenderer (buildDrawListCached with its own GridCache, hitTest Inspect), wholeSongClicks (32 x 32 grid + up to 1,024 note centres evenly in paint order) and the drawn-note oracle (latest paint index wins, column buckets) in src/pianoroll/whole_song_bench.cpp
- [X] T005 [US1] Implement the hit comparison of measureWholeSong (bench.hit_mismatch, up to 10 examples "x,y view=<id> drawn=<id>") in src/pianoroll/whole_song_bench.cpp
- [X] T006 [US1] In tests/core_standalone/whole_song_bench_check.cpp mode `ac01`: product on song160 and notes100k, 0 mismatches; planted density renderer (same frames, click mapped to another note of the same column) fails with bench.hit_mismatch; empty song: every click "no note"

## Phase 4: User Story 2 - Cold and warm frames measured including drawing (P1)

- [X] T007 [US2] Implement the timing of measureWholeSong (cold frame then warm frames, steady_clock from prepare start to draw end, nearest-rank p50/p95, "33 ms: met|missed", bench.target_missed only when enforceTarget and NDEBUG) in src/pianoroll/whole_song_bench.cpp
- [X] T008 [US2] In the check mode `ac02`: notes100k (20 warm frames) and notes1m (5 warm frames) rows printed with every figure; planted deferred renderer (prepare returns at once, 40 ms in draw, 3 warm frames on song160) reports p95 >= 40 ms and "missed"; unknown stress case refused before measuring
- [X] T009 [US2] In the check mode `ac03`: forced raster on notes1m and song160, p95 printed, clicks mapped independently with 0 mismatches; planted LOD hit grid (product frames, click snapped to a 16-pixel grid cell's first note) fails on hits while its timing row is printed like the product's

## Phase 5: Polish

- [X] T010 Re-run the configure (new globbed source), build mg_core_tests and run `ctest -R "backlog\.cap_0010\."`

## Dependencies

T001, T002 -> T003 -> T004, T005, T007 -> T006, T008, T009 -> T010. MVP = US1. T006/T008/T009 share one check file (not parallel).
